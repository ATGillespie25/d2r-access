#include "eclipse_watch.h"
#include "game_session.h"
#include "native_eclipse.h"
#include "quest_service.h"
#include "quest_progress.h"
#include "quest_seals.h"
#include "localization.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_priority.h"
#include "speech_strings.h"
#include "test_support.h"

#include <windows.h>
#include <map>

using namespace D2RAccess;
namespace {
using K = D2RL::Lifecycle::GameplayEventKind;
std::vector<D2RL::Lifecycle::GameplayEventListener> listeners;
D2RL::ConsoleCommandCallback console = nullptr;
std::vector<std::string> speech, panels;
bool interrupted = false, ownsSpeech = false, available = true, visible = false;
unsigned long long heldUntil = 0;
bool serviceAvailable = true;
int removed = 0;
uintptr_t act = 0; // the act the client holds, none outside a game
bool dark = false; // the client's eclipse flag
uintptr_t panel = 0;
PlayScreen::State ui = PlayScreen::State::Playing;
std::string title = "Misiones", shortText = "El Cubil del Mal", longText = "Monstruos restantes: 3";
const std::map<std::string, std::string, std::less<>> strings{
	{"qstsa1q1", "El Cubil del Mal"}, {"qstsa1q14", "Monstruos restantes: %d"}};

auto RegisterListener(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEventListener* listener, D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
	listeners.push_back(*listener); *handle = listeners.size(); return D2RL::Lifecycle::Result::Success;
}
auto UnregisterListener(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle) noexcept -> D2RL::Lifecycle::Result {
	++removed; return D2RL::Lifecycle::Result::Success;
}
const D2RL::LifecycleService lifecycle{.serviceSize = D2RL::LifecycleServiceSize, .serviceVersion = D2RL::LifecycleService::AbiVersion,
	.registerGameplayEventListener = RegisterListener, .unregisterGameplayEventListener = UnregisterListener};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** result) noexcept -> D2RL::ServiceQueryResult {
	if (!serviceAvailable || id != D2RL::ServiceId::Lifecycle) return D2RL::ServiceQueryResult::Unavailable;
	*result = &lifecycle; return D2RL::ServiceQueryResult::Success;
}
bool RegisterCommand(const D2RL::PluginContext*, const D2RL::ConsoleCommandRegistration* command) noexcept {
	Check(std::string_view(command->name) == "access-quests", "quest toggle is registered");
	console = command->callback; return true;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .registerConsoleCommand = RegisterCommand, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

void Event(K kind, uint32_t player = 42, uint64_t session = 1) {
	const D2RL::Lifecycle::GameplayEvent event{.structSize = D2RL::Lifecycle::GameplayEventSize,
		.kind = kind, .playerId = player, .sessionGeneration = session, .questRecordId = 1};
	for (const auto& listener : listeners) if (listener.kind == kind) listener.callback(&context, &event, nullptr);
}
void Level(int32_t level) {
	const D2RL::Lifecycle::GameplayEvent event{.structSize = D2RL::Lifecycle::GameplayEventSize,
		.kind = K::LevelChanged, .playerId = 42, .sessionGeneration = 1, .currentValue = level};
	for (const auto& listener : listeners) if (listener.kind == K::LevelChanged) listener.callback(&context, &event, nullptr);
}
void Tick() { QuestService::Tick(&context, ownsSpeech); }
void Wait() {
	// Exercise real deferred service scheduling; exact timing is asserted only
	// by the pure reader tests. Poll through one documented alert window.
	const auto end = GetTickCount64() + QuestProgress::AlertDelayMs;
	while (GetTickCount64() < end) { Tick(); Sleep(1); }
	Tick();
}
auto Command(const char* arg) {
	D2RL::ConsoleCommandContext command{};
	command.plugin = &context; command.args = arg; command.argsLength = static_cast<uint32_t>(strlen(arg));
	// "on" and "off" are the switch of the settings list; the rest is the console's.
	const std::string_view word(arg);
	if (word == "on" || word == "off") {
		QuestService::SetEnabled(word == "on"); Tick(); return D2RL::ConsoleCommandResult::Handled;
	}
	const auto result = console(nullptr, &command, nullptr); Tick(); return result;
}
}
namespace D2RAccess::NativeWidgets {
bool IsAvailable() { return available; }
uintptr_t FindPanel(std::string_view name) { return name == "QuestLogPanelExpansion" ? panel : 0; }
std::string TextAt(std::string_view, std::span<const std::string> path) {
	if (path[0] == "Title") return title;
	if (path[0] == "ShortDescription") return shortText;
	return longText;
}
}
namespace D2RAccess::NativeUi { bool Visible(uintptr_t) { return visible; } }
namespace D2RAccess::PanelState { const std::vector<std::string>& OpenPanels() { return panels; } }
namespace D2RAccess::Localization {
std::string Text(std::string_view key) { const auto found = strings.find(key); return found == strings.end() ? std::string() : found->second; }
std::string Text(uint32_t id) { return id == 3714 ? "El Cubil del Mal" : std::string(); }
}
namespace D2RAccess::PlayScreen { bool InPlay() { return ui == State::Playing; } }
namespace D2RAccess::NativeEclipse {
std::optional<Sky> Read() { return act ? std::optional<Sky>(Sky{act, dark}) : std::nullopt; }
}
namespace D2RAccess::CairnScrollService {
void Tick(const D2RL::PluginContext*, uint64_t, bool, bool) {}
void Reset() {}
}
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool interrupt) { speech.emplace_back(text); interrupted = interrupt; }
void Tell(std::string_view text, const News& news) { Speak(text, news.interrupt); heldUntil = news.holdMs ? GetTickCount64() + news.holdMs : 0; }
void Lead(std::string_view text, unsigned long long untilMs) { Speak(text, false); heldUntil = untilMs; }
unsigned long long LastSpoken() { return 0; }
}
namespace D2RAccess::AsyncLog {
void Info(const D2RL::PluginContext*, const char*) noexcept {}
void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void Warn(const D2RL::PluginContext*, const char*) noexcept {}
void WarnF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void ErrorF(const D2RL::PluginContext*, const char*, ...) noexcept {}
}

// Each scene sets up its own state and CMakeLists.txt runs each as its own test, in parallel;
// with no argument they all run in turn. Add a new scene to both lists.
namespace {
// Puts the fakes and the service's switches back as a fresh process has them.
void Fresh() {
	QuestService::Unregister(); GameSession::Unregister();
	listeners.clear(); speech.clear(); panels.clear();
	interrupted = ownsSpeech = visible = dark = false;
	available = serviceAvailable = true;
	heldUntil = 0; removed = 0; act = 0; panel = 0;
	ui = PlayScreen::State::Playing;
	longText = "Monstruos restantes: 3";
	Strings::Select(Strings::Language::esES);
}
void InGame() {
	Fresh();
	if (!GameSession::Register(&context) || !QuestService::Register(&context)) { std::cerr << "FAIL: scene setup cannot register\n"; std::exit(1); }
	Event(K::GameJoined); Event(K::LocalPlayerReady);
}
// In a game whose journal panel has been read once, silently. The first tick samples the game
// with no panel yet.
void WithJournal() {
	InGame(); Tick();
	panel = 1; Wait(); Check(speech.empty(), "the first readable objective becomes a silent baseline");
}

void Registration() {
	Fresh();
	Check(GameSession::Register(&context) && QuestService::Register(&context), "quest service subscribes to the game session");
	QuestService::Note("SetQuestAlert"); Wait(); Check(speech.empty(), "front-end quest traffic stays silent");
	QuestService::Unregister(); GameSession::Unregister(); serviceAvailable = false;
	Check(!GameSession::Register(&context) && !QuestService::Register(&context), "missing lifecycle service fails gracefully");
}
void Fallback() {
	InGame();
	QuestService::Note("SetQuestAlert"); QuestService::Note("QuestUpdate");
	ui = PlayScreen::State::Dialogue; Wait(); Check(speech.empty(), "dialogue holds a real quest update");
	ui = PlayScreen::State::Playing; Tick();
	Check(speech.size() == 1 && speech.back() == Strings::Current().questUpdated && !interrupted, "one localized fallback is spoken without interrupt when no panel exists");
}
void Navigation() {
	InGame();
	QuestService::Note("SelectQuest"); QuestService::Note("SelectTab"); Wait();
	Check(speech.empty(), "ordinary journal navigation never creates an update alert");
}
// One sequence: rejected events must leave the record free, and the repeat must be that record.
void Completion() {
	InGame();
	Event(K::QuestCompleted, 99); Event(K::QuestCompleted, 42, 99); Wait();
	Check(speech.empty(), "foreign players and sessions are rejected");
	Event(K::QuestCompleted); ownsSpeech = true; Wait();
	Check(speech.empty(), "the existing UI reader has speech priority");
	ownsSpeech = false; Tick();
	Check(speech.size() == 1 && speech.back() == Strings::Current().questGoalDone && !interrupted, "SDK primary goal completion has its own announcement");
	speech.clear(); Event(K::QuestCompleted); Wait(); Check(speech.empty(), "completion records are diff-gated");
}
// One sequence: each step is a change against what the step before left in the journal.
void Journal() {
	WithJournal();
	longText = "Monstruos restantes: 2"; Wait();
	Check(speech.size() == 1 && speech.back() == "Monstruos restantes: 2", "native text changes reach the real speech service wiring");
	speech.clear(); visible = true; panels = {"QuestLogPanelExpansion"}; QuestService::Note("SelectQuest");
	longText = "Monstruos restantes: 1"; Wait(); Check(speech.empty(), "the open journal is left to its UI reader");
	visible = false; panels.clear(); QuestService::Note("Close"); Wait(); Check(speech.empty(), "closing the journal does not replay its text");
}
// One sequence: the switch stays as the command before left it.
void Toggle() {
	WithJournal();
	Check(Command("off") == D2RL::ConsoleCommandResult::Handled && speech.back() == Strings::Current().questAlertsDisabled, "announcements can be disabled");
	speech.clear(); QuestService::Note("QuestUpdate"); Wait(); Check(speech.empty(), "disabled announcements do not accumulate");
	Command("on"); Check(speech.back() == Strings::Current().questAlertsEnabled, "announcements can be reenabled"); speech.clear();
	Check(Command("invalid") == D2RL::ConsoleCommandResult::InvalidArguments, "unknown console actions are rejected");
}
void Seals() {
	InGame();
	QuestSeals::Observe(1, 2, false); QuestSeals::Observe(1, 2, true); ownsSpeech = true; Tick();
	Check(speech.empty(), "a seal's opening waits while the UI reader has the speech");
	ownsSpeech = false; Tick();
	Check(speech.size() == 1 && speech.back() == QuestSeals::LeftText(4, Strings::Current()) && !interrupted, "an opened seal says how many are left");
	speech.clear(); Tick(); Check(speech.empty(), "one opening is said once");
}
// One sequence: the fall follows a darkness that came with the act and lifted, in the same act.
// Its wait of EclipseWatch::ActSettleMs is the game's own timing and sets this scene's length.
void Eclipse() {
	InGame();
	Level(40); act = 1; Tick(); dark = true; Tick(); // Lut Gholein: a game joined while the quest runs
	Check(speech.empty(), "the darkness arriving with the act is not the eclipse falling");
	Check(QuestService::Eclipsed(41) && !QuestService::Eclipsed(75), "while it is dark Act II's area descriptions say the eclipse");
	Check(QuestService::Eclipsed(40) && QuestService::Eclipsed(74) && !QuestService::Eclipsed(39),
		"the eclipse lies over Act II, from Lut Gholein to the Arcane Sanctuary");
	dark = false; Tick(); Check(!QuestService::Eclipsed(44), "no eclipse before the quest or once its altar falls");
	Level(44); Sleep(static_cast<DWORD>(EclipseWatch::ActSettleMs)); Tick(); // the Lost City
	dark = true; const auto before = GetTickCount64(); Tick();
	Check(speech.size() == 1 && speech.back() == Strings::Current().questEclipse, "the land going dark is said");
	Check(!interrupted && heldUntil >= before + SpeechPriority::SpokenMs(Strings::Current().questEclipse),
		"the eclipse waits its turn, and nothing cuts it off while it is said (a tester, 2026-10-28)");
	speech.clear(); Tick(); Check(speech.empty(), "the eclipse is said once");
	act = 0; Check(!QuestService::Eclipsed(44), "outside a game there is no eclipse to tell"); act = 1;
}
// The watch alone, on a clock the test hands it.
void EclipseTiming() {
	EclipseWatch::Watch watch;
	constexpr uint64_t Settled = EclipseWatch::ActSettleMs;
	Check(!watch.Update(0, 1, false) && !watch.Update(Settled - 1, 1, true), "a rise just after the act loads is not a fall");
	Check(!watch.Update(Settled, 1, false) && watch.Update(Settled + 1, 1, true), "a rise later on is");
	Check(!watch.Update(Settled + 2, 1, true), "and it falls once");
	Check(!watch.Update(Settled + 3, 2, false) && !watch.Update(Settled + 4, 2, true), "another act's load starts the wait again");
}
void Leaving() {
	InGame();
	QuestService::Note("QuestUpdate"); Event(K::GameLeft); Wait(); Check(speech.empty(), "leaving the game discards pending announcements");
}

struct Scene { std::string_view name; void (*run)(); };
constexpr Scene Scenes[] = {
	{"registration", Registration}, {"fallback", Fallback}, {"navigation", Navigation},
	{"completion", Completion}, {"journal", Journal}, {"toggle", Toggle}, {"seals", Seals},
	{"eclipse", Eclipse}, {"eclipse-timing", EclipseTiming}, {"leaving", Leaving},
};
}

int main(int argc, char** argv) {
	const std::string_view wanted = argc > 1 ? argv[1] : "";
	bool ran = false;
	for (const auto& scene : Scenes) {
		if (argc > 1 && scene.name != wanted) continue;
		scene.run();
		ran = true;
	}
	if (argc > 2 || !ran) { std::cerr << "FAIL: expected no argument or one scene name\n"; return 1; }
	Passed();
}
