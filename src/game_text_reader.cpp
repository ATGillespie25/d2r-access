#include "async_log.h"
#include "area_name.h"
#include "click_words.h"
#include "game_text_reader.h"

#include "hire_news_service.h"

#include "control_hints.h"
#include "controller_text.h"
#include "covered_message.h"
#include "cursor_voice.h"
#include "descriptions.h"
#include "dialog_answer.h"
#include "dialogue_voice.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "interaction_reader.h"
#include "localization.h"
#include "menu_actions.h"
#include "menu_cursor_service.h"
#include "menu_mouse.h"
#include "modal_reader.h"
#include "native_entities.h"
#include "native_controller_help.h"
#include "generated/panel_widgets.h"
#include "native_ui.h"
#include "native_memory.h"
#include "native_widgets.h"
#include "news.h"
#include "npc_speech.h"
#include "panel_state.h"
#include "place_here.h"
#include "quest_pane.h"
#include "quest_progress.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "tab_reader.h"
#include "text_field.h"
#include "trade_service.h"
#include "ui_text.h"
#include "ui_notifications.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <string>
#include <unordered_set>
#include <vector>

namespace D2RAccess::GameTextReader {
namespace {
using UiText::Surface;
// How often play is read with no window open. With one, every update is: a look takes 0.3 ms, 1.0 at most (MEASURED
// 2026-12-31, 1231 looks), and what the player has just asked for is in it.
constexpr uint64_t PollMs = 33;
const D2RL::PluginContext* g_context = nullptr;
std::atomic<bool> g_enabled{true}, g_repeat{false}, g_dump{false}, g_mercenaryBark{true}, g_voicedDialogue{false};
// The mercenary's level-up line (ui.json "merclevelup"), drawn over its head.
constexpr const char* MercenaryLevelUpKey = "merclevelup";
bool g_inGame = false, g_ownedFocus = false, g_wasEnabled = true;
bool g_interactionFocus = false;
// Row shapes (their nodes' names) already described in the log this session; a few dozen at most.
constexpr size_t MaxRowShapes = 32;
std::unordered_set<std::string> g_rowShapes;
// The quest footer last offered, so a changed one is spoken once (ControlHints).
std::string g_spokenHelp;
uint64_t g_lastPoll = 0;
UiText::Reader g_reader, g_areaReader;
AreaName::Names g_area;
UiNotifications::Reader g_notices;
DialogueVoice::HeldLines g_heldLines;
CoveredMessage::Watch g_shopMessage;

void Reset() {
	if (g_ownedFocus || g_interactionFocus) ScreenReader::Stop();
	g_reader.Reset();
	g_areaReader.Reset();
	g_notices.Reset();
	g_heldLines.Closed();
	g_shopMessage.Reset();
	InteractionReader::Reset();
	TabReader::Reset();
	g_interactionFocus = false;
	g_ownedFocus = false;
	PlaceSpeech::Shared().Reset();
	g_spokenHelp.clear();
	g_lastPoll = 0;
	g_repeat.store(false);
	FocusTracker::Reset();
}

// The existing catalog remains responsible for options/values and other
// established controls. Runtime list rows and uncatalogued buttons have a
// native text fallback, shared by all in-game panels.
bool NeedsFallback(const UiText::Snapshot& snapshot) {
	if (snapshot.nodes.empty()) return false;
	const auto& widget = snapshot.nodes.front();
	if (widget.kind == UiText::Kind::ListItem) return true;
	if (widget.kind != UiText::Kind::Button) return false;
	for (const auto& panel : Generated::PanelCatalog) {
		if (snapshot.name != panel.panel) continue;
		for (size_t i = 0; i < panel.count; ++i) {
			if (widget.name == panel.widgets[i].name) return false;
		}
	}
	return true;
}

int Priority(const UiText::Snapshot& snapshot, const NativeUi::Focus& focus) {
	// The panel receiving controller input is authoritative. When an automatic
	// message has no focus, read that overlay before the NPC menu underneath it.
	int score = snapshot.surface == Surface::Tip ? 3000 : snapshot.surface == Surface::Narrative ? 2000 : 1000;
	if (snapshot.panel == focus.panel) score += 100;
	const auto& open = PanelState::OpenPanels();
	const auto it = std::find(open.begin(), open.end(), snapshot.name);
	if (it != open.end()) score += static_cast<int>(it - open.begin());
	return score;
}

// A bar of tabs by the words its tabs are said with: the one in focus, or else the open one.
void NameTabs(UiText::Snapshot& snapshot) {
	for (auto& node : snapshot.nodes) {
		if (node.kind != UiText::Kind::Tabs) continue;
		int tab = NativeUi::SelectedTab(node.id);
		std::string caption = node.text;
		if (node.id == snapshot.focus)
			if (auto focused = NativeUi::FocusedTabText(node.id); !focused.empty()) {
				tab = static_cast<int32_t>(NativeUi::FocusSelection(node.id));
				caption = std::move(focused);
			}
		node.text = TabReader::Caption(snapshot.panel, tab, UiText::Clean(caption));
	}
}

// A quest is clicked as the keyboard's cursor comes to it: until the game has changed the pane, it is the quest's before.
bool QuestUnderWay(const UiText::Readout& readout) {
	return readout.pane && (QuestPane::Shared().Owes() || (readout.body.empty() && MenuMouse::Busy()));
}

void Dump(const D2RL::PluginContext* context, const UiText::Snapshot& snapshot) {
	D2RAccess::AsyncLog::InfoF(context, "[text-tree] %s panel=%p focus=%p nodes=%zu", snapshot.name.c_str(),
		reinterpret_cast<void*>(snapshot.panel), reinterpret_cast<void*>(snapshot.focus), snapshot.nodes.size());
	for (const auto& node : snapshot.nodes) {
		D2RAccess::AsyncLog::InfoF(context, "[text-tree] parent=%d id=%p type=%s name=%s enabled=%u toggled=%d text=\"%s\"",
			node.parent, reinterpret_cast<void*>(node.id), node.type.c_str(), node.name.c_str(), node.enabled ? 1u : 0u,
			node.toggled ? (*node.toggled ? 1 : 0) : -1, UiText::Clean(node.text).c_str());
	}
}

// `place`: what is in focus, named by the end of the words; none when they name no control.
void Speak(const D2RL::PluginContext* context, const UiText::Readout& readout, const UiText::Announcement& announcement, bool interrupt,
	const PlaceSpeech::Place& place = {}) {
	if (announcement.text.empty()) return;
	D2RAccess::AsyncLog::InfoF(context, "[text] %s -> \"%s\"", readout.context.c_str(), announcement.text.c_str());
	const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Text, announcement.focus.empty() && readout.heading.empty() ? PlaceSpeech::Place{} : place,
		announcement.text, interrupt, announcement.focus);
	// Behind what came of hiring, when that is still to be told (hire_news.h).
	if (!line.text.empty() && !HireNews::Keep(line.text, line.interrupt)) ScreenReader::Speak(line.text, line.interrupt);
}

// A dialogue's words, unless the game's own voice says them. Held back they stay the reader's last
// words, so the repeat key says them for as long as the dialogue is open.
void SpeakDialogue(const D2RL::PluginContext* context, const UiText::Readout& readout, UiText::Announcement announcement, bool interrupt,
	const PlaceSpeech::Place& place) {
	if (announcement.text.empty()) return;
	const auto option = NpcSpeech::Current();
	auto part = DialogueVoice::Part(readout, announcement, option, g_voicedDialogue.load());
	if (!part.held.empty()) {
		if (g_heldLines.Fresh(part.held)) ScreenReader::Withhold(part.held, "dialogue", "game voice");
		// The choice that opened the dialogue must not talk over it either.
		if (part.say.empty() && interrupt) ScreenReader::Stop();
	} else if (announcement.text != announcement.focus) {
		const auto name = DialogueVoice::Name(option);
		D2RAccess::AsyncLog::InfoF(context, "[text] dialogue read: NPC Speech is %.*s", static_cast<int>(name.size()), name.data());
	}
	announcement.text = std::move(part.say);
	Speak(context, readout, announcement, interrupt, place);
}

// The box a shop refuses in, while the cursor is on the goods.
void WatchShop(const D2RL::PluginContext* context, bool covered, const UiText::Snapshot& box, uint64_t now) {
	switch (g_shopMessage.Update(covered, CoveredMessage::Words(box), MenuActions::LastClick(), now)) {
	case CoveredMessage::Watch::News::None: return;
	case CoveredMessage::Watch::News::Said:
		AsyncLog::InfoF(context, "[text] beside the shop -> \"%s\"", g_shopMessage.Shown().c_str());
		ScreenReader::Speak(g_shopMessage.Shown(), true);
		return;
	case CoveredMessage::Watch::News::Closed:
		// The shop has the player again: what the cursor is on says so.
		AsyncLog::Info(context, "[text] the box beside the shop closed: the cursor's place is named again");
		InteractionReader::NameAgain();
		MenuCursorService::NameAgain();
	}
}

// The banner says "Entering The Blood Moor", which the level's own name has told already. Words under it, a terror
// zone's, are its own.
std::string BesideTheName(UiText::Snapshot banner) {
	std::erase_if(banner.nodes, [](const UiText::Node& node) { return node.name == "NameText"; });
	for (auto& node : banner.nodes) node.parent = -1;
	return UiText::Describe(banner).body;
}

void NoteArea(const D2RL::PluginContext* context, std::string text, const char* from) {
	if (text.empty()) return;
	AsyncLog::InfoF(context, "[text] area from %s -> \"%s\"", from, text.c_str());
	News::Note({.kind = News::Kind::Area, .words = [text = std::move(text), level = GameSession::Now().level] {
		return GameSession::Now().level == level ? text : std::string{}; }});
}

// The first time an area with hand-written words is entered, how to hear them
// (a tester, 2026-10-16), after its name.
void AreaHint(const D2RL::PluginContext* context, std::string_view area) {
	constexpr uint32_t ViewGlyph = 0xE006; // Strings::Table::controllerButtons[6], "View"
	if (ClickWords::Keyboard() || !Descriptions::HintDue()) return;
	const auto button = ControllerText::Button(ViewGlyph);
	char hint[300]{};
	std::snprintf(hint, sizeof hint, Strings::Current().areaDescriptionHint, std::string(button).c_str());
	D2RAccess::AsyncLog::InfoF(context, "[descriptions] hint for \"%s\"", std::string(area).c_str());
	News::Note(News::Kind::Hint, hint);
}

void OnSession(const D2RL::PluginContext* context, const GameSession::Event& event) {
	if (event.kind == GameSession::Kind::Joined || event.kind == GameSession::Kind::Left) g_area.Reset();
	if (event.kind != GameSession::Kind::Level) {
		Reset();
		g_inGame = event.now.ready;
		AsyncLog::InfoF(context, "[text] reader starts afresh, player ready %s", g_inGame ? "yes" : "no");
	} else if (event.now.level && event.now.level != event.before.level) {
		const auto name = NativeEntities::LevelName(static_cast<uint32_t>(event.now.level));
		auto text = g_area.Entered(name);
		if (!g_enabled) return;
		NoteArea(context, std::move(text), "the level");
		if (!name.empty()) AreaHint(context, name);
	}
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context || !GameSession::Subscribe("text", GameSession::Games | GameSession::Kind::Level, OnSession)) return false;
	g_context = context;
	D2RAccess::AsyncLog::Info(context, "[text] In-game text reader registered; waiting for local player.");
	return true;
}

void Unregister() {
	GameSession::Unsubscribe(OnSession);
	g_context = nullptr;
	g_inGame = false;
	Reset();
	NativeUi::Reset();
}

// A sighted player sees who says a line drawn over a head; the mercenary's
// level-up line names it (a tester, 2026-10-13).
std::string NameSpeaker(std::string text) {
	if (!g_mercenaryBark.load()) return text;
	const auto bark = UiText::Clean(Localization::Text(MercenaryLevelUpKey));
	if (bark.empty() || text.find(bark) == std::string::npos) return text;
	char phrase[300]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().mercenarySays, text.c_str());
	return phrase;
}

bool Tick(const D2RL::PluginContext* context) {
	if (ScreenReader::Quiet()) PlaceSpeech::Shared().Silent();
	const bool enabled = g_enabled.load();
	if (enabled != g_wasEnabled) {
		Reset();
		g_wasEnabled = enabled;
		ScreenReader::Speak(enabled ? Strings::Current().gameTextEnabled : Strings::Current().gameTextDisabled, true);
	}
	// The front end's highlight keeps its detail and controls on the right stick (a tester, 2026-10-19).
	if (!g_inGame) InteractionReader::TickFrontEnd(context);
	if (!g_inGame || !enabled || !NativeWidgets::SupportsTree()) return false;
	const uint64_t now = GetTickCount64();
	const NativeMemory::ReadScope readScope;
	const NativeUi::Focus focus = NativeUi::CurrentFocus();
	const bool window = focus.widget || !PanelState::OpenPanels().empty();
	// Between two polls a menu may have opened: a control the next one reads is not the focus reader's to
	// name first ("Return to Game, button", then "Return to Game" 17 ms later, 2026-12-27).
	if (!window && now - g_lastPoll < PollMs) return g_ownedFocus || g_interactionFocus || InteractionReader::HandlesFocus(focus);
	g_lastPoll = now;
	const auto focusedSurface = NativeUi::Classify(focus.panel).surface;
	const bool nativeControlFocus = InteractionReader::HandlesFocus(focus);
	const bool dump = g_dump.exchange(false);
	UiText::Readout active, area;
	std::string besideArea;
	std::vector<std::string> notices;
	std::vector<UiNotifications::Delivery> deliveries;
	int best = -1;
	bool dialogueOpen = false;
	const bool shopFocus = focus.widget && NativeWidgets::ReadName(focus.panel) != DialogAnswer::Choices
		&& std::ranges::find(PanelState::OpenPanels(), CoveredMessage::Shop) != PanelState::OpenPanels().end();
	UiText::Snapshot shopBox;
	auto panels = NativeUi::Panels();
	if (focus.panel && std::find(panels.begin(), panels.end(), focus.panel) == panels.end()) panels.push_back(focus.panel);
	for (uintptr_t panel : panels) {
		const auto type = NativeUi::Classify(panel);
		if (type.surface == Surface::Target) continue; // shared interaction reader, passive HUD target
		if (!NativeUi::Visible(panel) || (type.surface == Surface::Other && panel != focus.panel)) continue;
		dialogueOpen = dialogueOpen || type.surface == Surface::Narrative;
		if (type.surface == Surface::Menu && NativeWidgets::ReadName(panel) == DialogAnswer::Choices) {
			shopBox = NativeUi::Snapshot(panel, 0);
		}
		// The interaction reader owns this archetype. Avoid a full panel walk that
		// this loop would immediately discard; keep explicit diagnostic dumps.
		if (!dump && nativeControlFocus && type.surface == Surface::Other) continue;
		const bool notification = type.surface == Surface::Notice || type.surface == Surface::NotificationFeed;
		// A different menu/modal receiving input covers this conversation. An
		// area banner is passive and may still be announced without taking focus.
		if (!notification && type.surface != Surface::Area && focus.widget && focus.panel != panel && focusedSurface == Surface::Other) continue;
		auto snapshot = NativeUi::Snapshot(panel, panel == focus.panel ? focus.widget : 0);
		if (snapshot.surface == Surface::Menu) NameTabs(snapshot);
		if (snapshot.nodes.empty()) continue;
		if (dump) Dump(context, snapshot);
		if (notification) {
			const auto messages = UiNotifications::Describe(snapshot);
			notices.insert(notices.end(), messages.begin(), messages.end());
			const auto latest = UiNotifications::Deliveries(snapshot);
			deliveries.insert(deliveries.end(), latest.begin(), latest.end());
			continue;
		}
		if (snapshot.surface == Surface::Other) continue;
		dialogueOpen = dialogueOpen || snapshot.surface == Surface::Narrative;
		auto readout = UiText::Describe(snapshot);
		if (readout.Empty()) continue;
		if (!readout.body.empty() && panel == focus.panel && focus.widget) {
			const auto selected = std::find_if(snapshot.nodes.begin(), snapshot.nodes.end(), [&](const UiText::Node& node) {
				return node.id == focus.widget && node.kind == UiText::Kind::QuestButton;
			});
			if (selected != snapshot.nodes.end()) {
				auto help = NativeControllerHelp::ForFocus(focus);
				if (!help.empty()) readout.help = help;
			}
		}
		if (snapshot.surface == Surface::Area) { area = readout; besideArea = BesideTheName(std::move(snapshot)); continue; }
		const int priority = Priority(snapshot, focus);
		if (priority > best) { best = priority; active = readout; }
	}
	if (best < 0 && focus.widget && !nativeControlFocus) {
		auto snapshot = NativeUi::Snapshot(focus.widget, focus.widget);
		snapshot.name = NativeWidgets::ReadName(focus.panel);
		const bool row = NeedsFallback(snapshot);
		// Each shape of row is described once a session: what a list's rows hold, read from the log.
		std::string shape;
		for (const auto& node : snapshot.nodes) shape += node.name + "/";
		const bool newShape = row && g_rowShapes.size() < MaxRowShapes && g_rowShapes.insert(shape).second;
		if (dump || newShape) Dump(context, snapshot);
		if (row) {
			active = UiText::Describe(snapshot);
			// A row snapshotted alone is always at index 0, so the row itself tells one from the next:
			// a move onto another row with the same words is still heard (a Chronicle category of
			// undiscovered uniques is rows of "Ring", a tester, 2026-11-02).
			if (!active.Empty()) active.focusKey = std::to_string(focus.widget);
		}
	}
	if (!dialogueOpen) g_heldLines.Closed();
	WatchShop(context, shopFocus, shopBox, now);
	TradeService::NamePrompt(active);
	const bool owns = !active.Empty();
	// The tab is detected BEFORE the window behind it is read. A tab change is
	// a context change, so its name has to lead; reading the window first meant
	// the window started speaking and was cut off mid-word by the name a moment
	// later, which is the interruption the queueing was supposed to stop.
	const auto tabChange = TabReader::Update(panels, focus, owns);
	if (!tabChange.empty()) {
		CursorVoice::Waits(); // the page is read behind its name
		D2RAccess::AsyncLog::InfoF(context, "[tabs] %s: %s", tabChange.c_str(), TabReader::Detail().c_str());
	}
	if (owns) {
		// Menu creation may precede initial focus. Wait for the actual option.
		// On the tick a tab changed, say nothing at all: the name is spoken
		// below, and the window follows it on the next tick, queued behind it.
		if (tabChange.empty() && (active.surface != Surface::Menu || !active.option.empty())) {
			const bool underWay = QuestUnderWay(active);
			auto announcement = g_reader.Update(underWay ? UiText::Readout{} : active, now,
				active.pane && !QuestPane::Shared().Answered() ? QuestProgress::SettleMs : UiText::Reader::SettleMs);
			if (underWay || g_reader.Settling()) CursorVoice::Waits();
			const auto place = PlaceSpeech::PlaceOf(focus);
			// The act over the quests leads the first of them, and so does another one the pad turned to.
			if (!announcement.text.empty() && !active.heading.empty() && !PlaceSpeech::Shared().HeadingIs(active.heading)) {
				AsyncLog::InfoF(context, "[text] under \"%s\"", active.heading.c_str());
				PlaceSpeech::Shared().Owe(active.heading);
			}
			// What is read right after a tab changed follows the tab's name; it came a poll or two later and cut the
			// name off mid-word. The first readout only.
			const bool behindTab = !announcement.text.empty() && PlaceSpeech::Shared().Follows(announcement.text, place);
			if (behindTab) PlaceSpeech::Shared().HeadingHeard();
			const bool interrupt = announcement.interrupt && !behindTab;
			if (active.surface == Surface::Narrative) SpeakDialogue(context, active, announcement, interrupt, place);
			else Speak(context, active, announcement, interrupt, place);
			// The selected quest's footer ("Y: Play Quest Dialogue") is a control
			// hint: spoken unasked only last, with autodetail and control tooltips on.
			if (active.help != g_spokenHelp) {
				g_spokenHelp = active.help;
				ControlHints::SpeakAfter(context, active.help);
			}
		}
	} else if (g_ownedFocus) {
		ScreenReader::Stop();
		g_reader.Reset();
		g_spokenHelp.clear();
		FocusTracker::Reset();
	}
	g_ownedFocus = owns;
	const bool interaction = InteractionReader::Tick(context, now, focus, owns, tabChange);
	// The focus reader slept while a button held the speech, so what it said last is no longer what
	// was heard last: back on the control it named, it names it again (a tester, 2026-11-02: the
	// loot filter's dropdown after the icon buttons beside it).
	if (g_interactionFocus && !interaction) FocusTracker::Reset();
	g_interactionFocus = interaction;
	if (!area.Empty()) {
		const auto announcement = g_areaReader.Update(area, now);
		if (!announcement.text.empty()) {
			AsyncLog::InfoF(context, "[text] %s: \"%s\"", area.context.c_str(), announcement.text.c_str());
			// Without a level to go by, the banner is all there is.
			if (!GameSession::Now().level) NoteArea(context, announcement.text, "the banner");
			else NoteArea(context, g_area.Banner(announcement.text, besideArea, News::Waits(News::Kind::Area)), "the banner");
		}
	} else {
		g_areaReader.Reset();
		g_area.BannerGone();
	}
	for (const auto& notice : g_notices.Update(notices, now, deliveries, TextField::ReadChat().panel != 0)) {
		const auto text = NameSpeaker(TradeService::FixNotice(notice));
		D2RAccess::AsyncLog::InfoF(context, "[notice] %s", text.c_str());
		// An item put on that can't be was "I can't use this yet" in both voices, over the reason (2026-12-30).
		if (!g_voicedDialogue && DialogueVoice::OwnRefusal(notice, [](std::string_view key) { return UiText::Clean(Localization::Text(key)); })
			&& DialogueVoice::Voiced(NpcSpeech::Current())) {
			ScreenReader::Withhold(text, "game message", "game voice");
			continue;
		}
		// Who killed the player is said with the death screen.
		if (!News::On(News::Topic::GameNotices) || !ModalReader::TakesNotice(text)) News::Note(News::Kind::Notice, text);
	}
	if (g_repeat.exchange(false)) {
		const bool shop = shopFocus && !g_shopMessage.Shown().empty();
		const auto interacted = shop || owns ? std::string{} : InteractionReader::Repeat();
		const auto phrase = shop ? g_shopMessage.Shown() : !ModalReader::Told().empty() ? ModalReader::Told() : owns ? g_reader.Repeat()
			: !interacted.empty() ? interacted : !g_notices.Repeat().empty() ? g_notices.Repeat() : !g_area.Last().empty() ? g_area.Last() : g_areaReader.Repeat();
		if (!phrase.empty()) {
			ScreenReader::Speak(phrase, true);
			// Asked for again and answered: the cursor has not to name the place after it, which cut the answer
			// off ("Close" twice, 2026-12-29; a belt slot, 2026-12-30). Words that are not about the place do not count.
			const auto here = PlaceSpeech::PlaceOf(focus);
			const bool answered = shop || (owns ? g_reader.Said(active) : !interacted.empty() && InteractionReader::RepeatIsFor(here));
			if (answered) (void)PlaceSpeech::Shared().Name(shop ? PlaceSpeech::By::Message : owns ? PlaceSpeech::By::Text
				: PlaceSpeech::By::Readout, here, phrase, true);
		}
	}
	if (owns || g_interactionFocus) CursorVoice::Looked();
	return owns || g_interactionFocus;
}

void SetEnabled(bool enabled) { g_enabled.store(enabled); }
void RequestRepeat() { g_repeat.store(true); }
void RequestDump() { g_dump.store(true); }

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Enabled() { return g_enabled.load(); }
bool MercenaryBark() { return g_mercenaryBark.load(); }
void SetMercenaryBark(bool on) { g_mercenaryBark = on; }
bool VoicedDialogue() { return g_voicedDialogue.load(); }
void SetVoicedDialogue(bool on) { g_voicedDialogue = on; }
bool Owes() { return g_shopMessage.Waits(MenuActions::LastClick()); }
bool BesideShop() { return !g_shopMessage.Shown().empty(); }
}
