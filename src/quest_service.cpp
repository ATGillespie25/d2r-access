#include "quest_service.h"
#include "async_log.h"
#include "cairn_scroll_service.h"
#include "eclipse_watch.h"
#include "game_session.h"
#include "game_window.h"
#include "localization.h"
#include "layout_check.h"
#include "native_memory.h"
#include "native_quest_flags.h"
#include "native_eclipse.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "panel_state.h"
#include "quest_progress.h"
#include "quest_seals.h"
#include "play_screen.h"
#include "ui_text.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <cstring>
#include <functional>
#include <intrin.h>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace D2RAccess::QuestService {
namespace {
enum class Command { None, On, Off, Status };
// Stock layout names and child paths; both game modes share QuestLogPanel.
constexpr const char* PanelNames[] = {"QuestLogPanelExpansion", "QuestLogPanelOriginal"};
const std::string TitlePath[] = {"Title"};
const std::string ShortPath[] = {"ShortDescription"};
const std::string LongPath[] = {"LongDescription"};
constexpr uint64_t WatchMs = 500; // Background objective/counter sampling cadence.
// D2R 3.3.93787: the packet handler at 0x16C570 calls the stock quest-text
// builder after updating quest flags. Capture only that call's completed text.
constexpr uintptr_t BuilderRva = 0x16BD20, PacketHandlerRva = 0x16C570;
constexpr uintptr_t PacketBuilderReturnRva = 0x16D3F0, QuestRecordsRva = 0x1CDA7A0;
constexpr size_t QuestRecordCount = 41, QuestRecordSize = 0x18, QuestRecordTextOffset = 8;
constexpr size_t NativeTextLength = 300, NativeTextOffset = 2;
constexpr uint8_t BuilderPrefix[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x89, 0x4C, 0x24, 0x08,
	0x55, 0x48, 0x8D, 0x6C, 0x24, 0xA9};
struct CodeCheck { uintptr_t rva; size_t size; uint64_t hash; };
constexpr CodeCheck NativeChecks[] {
	{BuilderRva, 1807, 0xE2BE64710FBA0735ULL},
	{PacketHandlerRva, 4108, 0xCA5D9ABF4A4675EULL},
};

struct Reading {
	std::string panel, title, shortText, longText;
	bool open = false;
	bool operator==(const Reading&) const = default;
};
const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_command{Command::None};
bool g_enabled = true, g_seen = false;
// Act II's areas by Levels.txt Id: Lut Gholein is 40, the Arcane Sanctuary 74; Act III begins with
// the Kurast Docks, 75.
constexpr int ActTwoFirstLevel = 40, ActThreeFirstLevel = 75;
constexpr bool InActTwo(int level) { return level >= ActTwoFirstLevel && level < ActThreeFirstLevel; }
// The quest whose log line counts monsters left on a level (Levels.txt Id 8, "Act 1 - Cave 1": Den of Evil).
struct MonsterCount { const char* widget; int level; };
constexpr MonsterCount MonsterCounts[] = {{"Quest0", 8}};
std::atomic<int> g_countedLevel{0}, g_countedLeft{0};
// The Tainted Sun's eclipse falls soon after the player reaches the quest's levels; a sighted
// player sees the land go dark (a tester, 2026-10-20).
EclipseWatch::Watch g_eclipse;
constexpr uint32_t EclipseAbout = 1; // among the quests, which are known by a hash
uint64_t g_nextWatch = 0;
Strings::Language g_language = Strings::Language::enUS;
Reading g_last;
QuestProgress::Reading g_sample;
QuestProgress::Reader g_reader;
QuestProgress::PacketMatcher g_packets;
std::mutex g_packetMutex;
std::atomic<uintptr_t> g_nativeBase{0};
std::atomic<uint64_t> g_captureEpoch{0};
std::atomic<bool> g_nativeReady{false};
void* g_originalBuilder = nullptr;

uintptr_t NativeBuilder(uint32_t row, void* output) noexcept {
	const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	const uint64_t epoch = g_captureEpoch.load(std::memory_order_acquire);
	const bool ready = g_nativeReady.load(std::memory_order_acquire);
	const uintptr_t result = reinterpret_cast<uintptr_t(*)(uint32_t, void*)>(g_originalBuilder)(row, output);
	const uintptr_t base = g_nativeBase.load(std::memory_order_acquire);
	if (!ready || !base || caller != base + PacketBuilderReturnRva || row >= QuestRecordCount || !output) return result;
	std::array<uint8_t, NativeTextOffset + NativeTextLength> bytes{};
	uintptr_t keys = 0;
	uint16_t titleId = 0, recordTitleId = 0;
	if (!NativeMemory::Copy(reinterpret_cast<uintptr_t>(output), bytes.data(), bytes.size())
		|| !NativeMemory::Peek(base + QuestRecordsRva + row * QuestRecordSize + QuestRecordTextOffset, keys)
		|| !keys || !NativeMemory::Peek(keys, recordTitleId)) return result;
	std::memcpy(&titleId, bytes.data(), sizeof(titleId));
	const char* objective = reinterpret_cast<const char*>(bytes.data() + NativeTextOffset);
	const void* end = std::memchr(objective, 0, NativeTextLength);
	if (titleId != recordTitleId || !end || objective[0] == 0) return result;
	try {
		std::lock_guard lock(g_packetMutex);
		if (ready && g_nativeReady.load(std::memory_order_relaxed)
			&& epoch == g_captureEpoch.load(std::memory_order_relaxed))
			g_packets.Capture({row, titleId, std::string(objective), GetTickCount64()});
	} catch (...) { /* The stock quest update must not depend on our capture. */ }
	return result;
}

void InstallNative(const D2RL::PluginContext* context) {
	if (!context || !context->exeBase) return;
	if (!LayoutCheck::Verify(context, context->exeBase, NativeChecks, "quest-text", "a quest's news is read from its journal and the game's alerts only")) return;
	g_nativeBase.store(context->exeBase, std::memory_order_release);
	if (!context->InstallInlineHook(BuilderRva, BuilderPrefix, sizeof(BuilderPrefix),
		reinterpret_cast<void*>(&NativeBuilder), &g_originalBuilder)) {
		g_nativeBase.store(0, std::memory_order_release);
		FeatureReport::Note("quest-text");
		AsyncLog::Warn(context, "[quest] Native packet text hook unavailable; journal and generic alerts retained.");
		return;
	}
	AsyncLog::Info(context, "[quest] Verified native quest packet text capture installed.");
}

Reading Read() {
	Reading result;
	if (!NativeWidgets::IsAvailable()) return result;
	const NativeMemory::ReadScope scope;
	const auto& openPanels = PanelState::OpenPanels();
	for (const char* name : PanelNames) {
		const uintptr_t panel = NativeWidgets::FindPanel(name);
		if (!panel) continue;
		const bool open = NativeUi::Visible(panel)
			&& std::find(openPanels.begin(), openPanels.end(), name) != openPanels.end();
		if (!result.panel.empty() && !open) continue;
		result = {name, NativeWidgets::TextAt(name, TitlePath), NativeWidgets::TextAt(name, ShortPath),
			NativeWidgets::TextAt(name, LongPath), open};
		if (open) break;
	}
	return result;
}

// A reading of a monster-counting quest that shows its counter names the level and what is left.
void NoteCounter(const D2RL::PluginContext* context, const QuestProgress::Reading& reading,
	const QuestLog::Resolver& resolve) {
	if (reading.quest.empty()) return;
	for (const auto& count : MonsterCounts) {
		const auto* quest = QuestLog::ForWidget(count.widget);
		if (!quest || UiText::Clean(QuestLog::Title(*quest, resolve)) != reading.quest) continue;
		const auto left = QuestLog::CounterValue(*quest, reading.objective, resolve);
		if (!left || (g_countedLevel.load() == count.level && g_countedLeft.load() == *left)) return;
		g_countedLevel = count.level;
		g_countedLeft = *left;
		AsyncLog::InfoF(context, "[quest] counting monsters on level %d: %d left", count.level, *left);
		return;
	}
}

bool Ready() { return g_context && GameSession::Now().ready; }

void OnSession(const D2RL::PluginContext* context, const GameSession::Event& event) {
	if (event.kind == GameSession::Kind::QuestDone) {
		// Another player's quest is told too, and one of a game already left.
		if (!event.now.ready || !g_enabled || event.session != event.now.session || event.player != event.now.player) return;
		g_reader.Completed(event.quest, event.difficulty, GetTickCount64());
		AsyncLog::InfoF(context, "[quest] primary goal done: row=%u difficulty=%u", event.quest, event.difficulty);
		return;
	}
	Reset();
	g_countedLevel = 0;
	g_countedLeft = 0;
}

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg == "status") g_command = Command::Status;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
}

bool Register(const D2RL::PluginContext* context, bool nativeHooks) {
	g_context = context;
	if (!context || !GameSession::Subscribe("quests", GameSession::Games | GameSession::Kind::QuestDone, OnSession)) { Unregister(); return false; }
	(void)context->RegisterConsoleCommand("access-quests", Console, "Automatic quest announcements: status.");
	if (nativeHooks) InstallNative(context);
	AsyncLog::Info(context, "[quest] Automatic announcements registered.");
	return true;
}

void Unregister() {
	g_nativeBase.store(0, std::memory_order_release);
	GameSession::Unsubscribe(OnSession);
	g_context = nullptr;
	g_command = Command::None;
	CairnScrollService::Reset();
	Reset();
}

void Note(const char* command) {
	if (!Ready() || !g_enabled || !command) return;
	const std::string_view name(command);
	const uint64_t now = GetTickCount64();
	if (name == "SetQuestAlert" || name == "QuestUpdate") {
		g_reader.Alert(now);
		{ std::lock_guard lock(g_packetMutex); g_packets.Alert(now); }
		AsyncLog::InfoF(g_context, "[quest] update event: %s", command);
	} else if (name == "SelectQuest" || name == "SelectTab" || name == "Close") {
		g_reader.Navigate();
		{ std::lock_guard lock(g_packetMutex); g_packets.Reset(); }
		g_sample = {};
		g_seen = false;
	}
	g_nextWatch = now + QuestProgress::SettleMs;
}

// The quest's record row and the bit set as its darkness falls, both from the game's code: docs/quests.md.
constexpr int TaintedSunRow = 11;
constexpr uint16_t TaintedSunBegunBit = 1u << 2;

void WatchEclipse(const D2RL::PluginContext* context, uint64_t session, int level) {
	const auto sky = NativeEclipse::Read();
	if (!sky) return;
	const bool loading = PlayScreen::Loading();
	const bool begun = (NativeQuestFlags::Read(TaintedSunRow).value_or(0) & TaintedSunBegunBit) != 0;
	const auto change = g_eclipse.Update(session, sky->act, sky->dark, loading, begun);
	if (change == EclipseWatch::Watch::Change::Repeated) AsyncLog::InfoF(context, "[quest] the land was dark before, level %d, loading=%u begun=%u: not said", level, loading ? 1u : 0u, begun ? 1u : 0u);
	if (change == EclipseWatch::Watch::Change::Fell && InActTwo(level)) {
		AsyncLog::InfoF(context, "[quest] the eclipse fell at level %d", level);
		// It can wait out a fight, and the sun be back by then.
		News::Note({.kind = News::Kind::Quest, .words = [] {
			const auto now = NativeEclipse::Read();
			return std::string(now && now->dark ? Strings::Current().questEclipse : "");
		}, .about = EclipseAbout});
	}
}

void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	if (!g_context) return;
	const auto command = g_command.exchange(Command::None);
	if (command == Command::On || command == Command::Off) {
		g_enabled = command == Command::On;
		Reset();
	}
	if (command != Command::None)
		ScreenReader::Speak(g_enabled ? Strings::Current().questAlertsEnabled : Strings::Current().questAlertsDisabled, true);
	const bool foreground = GameWindow::InFront();
	const auto game = GameSession::Now();
	CairnScrollService::Tick(context, game.session, game.ready, foreground);
	// An opened seal says how many are left; it waits while a menu has the speech.
	if (game.ready && !uiOwnsSpeech)
		if (const auto left = QuestSeals::TakeOpening(game.session)) {
			const std::string text = QuestSeals::LeftText(*left, Strings::Current());
			AsyncLog::InfoF(context, "[quest] seal opened: %s", text.c_str());
			News::Note(News::Kind::Seal, text);
		}
	if (!game.ready || !g_enabled) return;
	if (g_language != Strings::Selected()) Reset(); // Never announce a locale change as progress.
	const bool canSpeak = !uiOwnsSpeech && PlayScreen::InPlay();
	WatchEclipse(context, game.session, game.level);
	const uint64_t now = GetTickCount64();
	if (now >= g_nextWatch) {
		g_nextWatch = now + WatchMs;
		const Reading reading = Read();
		if (!g_seen || reading != g_last) {
			const auto resolve = [](std::string_view key) { return Localization::Text(key); };
			g_sample = QuestProgress::Identify(reading.title, reading.shortText, reading.longText, resolve);
			g_sample.open = reading.open;
			AsyncLog::InfoF(context, "[quest] watch: %s %s | title=%s short=%s long=%s identified=%u",
				reading.panel.empty() ? "no panel" : reading.panel.c_str(), reading.open ? "open" : "closed",
				reading.title.c_str(), reading.shortText.c_str(), reading.longText.c_str(), !g_sample.quest.empty());
			NoteCounter(context, g_sample, resolve);
			g_last = reading;
			g_seen = true;
		}
	}
	if (!g_sample.open) {
		std::optional<QuestProgress::NativePacket> packet;
		{ std::lock_guard lock(g_packetMutex); packet = g_packets.Take(now); }
		if (packet) {
			const auto resolve = [](std::string_view key) { return Localization::Text(key); };
			const auto title = Localization::Text(packet->titleId);
			auto native = QuestProgress::Identify(title, title, packet->objective, resolve);
			if (!native.quest.empty()) {
				NoteCounter(context, native, resolve);
				g_reader.Correlate(std::move(native));
				AsyncLog::InfoF(context, "[quest] packet objective: row=%u title-id=%u", packet->row, packet->titleId);
			}
		}
	}
	const auto announcement = g_reader.Update(g_sample, now, canSpeak);
	std::string text;
	if (announcement.kind == QuestProgress::Kind::Updated) text = Strings::Current().questUpdated;
	else if (announcement.kind == QuestProgress::Kind::GoalDone) {
		text = Strings::Current().questGoalDone;
		if (!announcement.quest.empty()) text += Strings::Current().listSeparator + announcement.quest;
	}
	else if (announcement.kind == QuestProgress::Kind::Objective) text = announcement.objective; // whose quest it is stays in the log and the journal
	if (!text.empty()) {
		AsyncLog::InfoF(context, "[quest] announce: %s (%s)", text.c_str(), announcement.quest.c_str());
		News::Note(News::Kind::Quest, text, News::About(std::hash<std::string>{}(announcement.quest)));
	}
}

void Reset() {
	g_nativeReady.store(false, std::memory_order_release);
	g_reader.Reset();
	{ std::lock_guard lock(g_packetMutex);
		g_captureEpoch.fetch_add(1, std::memory_order_release);
		g_packets.Reset();
	}
	g_last = {};
	g_sample = {};
	g_seen = false;
	g_eclipse = {};
	g_nextWatch = 0;
	g_language = Strings::Selected();
	g_nativeReady.store(Ready() && g_enabled, std::memory_order_release);
}

int CountedLevel() { return g_countedLevel.load(); }

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Eclipsed(int level) {
	if (!InActTwo(level)) return false;
	const auto sky = NativeEclipse::Read();
	return sky && sky->dark;
}

bool Enabled() { return g_enabled; }
void SetEnabled(bool enabled) { g_command = enabled ? Command::On : Command::Off; }
bool Owes() { return g_reader.Waits(GetTickCount64()); }
}
