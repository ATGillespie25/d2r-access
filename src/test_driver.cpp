#include "test_driver.h"

#include "async_log.h"
#include "binding_store.h"
#include "delete_countdown.h"
#include "game_window.h"
#include "held_key_watch.h"
#include "body_state.h"
#include "input_actions.h"
#include "key_repeat.h"
#include "keyboard_menu.h"
#include "keyboard_service.h"
#include "loader_console.h"
#include "menu_cursor_service.h"
#include "menu_mouse.h"
#include "movement_service.h"
#include "native_list_rows.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "owed_answers.h"
#include "panel_state.h"
#include "play_screen.h"
#include "process_lifetime.h"
#include "screen_reader.h"
#include "situation_command.h"
#include "situation_gate.h"
#include "situation_items.h"
#include "situation_look.h"
#include "situation_service.h"
#include "skill_key_service.h"
#include "stay_behind.h"
#include "stopwatch.h"
#include "test_command.h"
#include "test_mode.h"
#include "test_pipe.h"
#include "test_typing.h"
#include "told_keys.h"
#include "typing_guard.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace D2RAccess::TestDriver {
namespace {
using D2RL::Input::Binding;
using D2RL::Input::Modifier;
using TestCommand::Command;
using TestCommand::Verb;

// How long nothing may be said, with nothing under way or owed, before the mod counts as settled. No wait for an answer
// is in it: OwedAnswers tells those. It is for what the game says unasked, and the late lines found so far came within 300 ms.
// A phrase isn't waited out to its end either: by then the pretended reader is told to have finished. Till then a line
// takes its time, so that one which cuts another off still does.
constexpr uint64_t QuietMs = 300;
// And at least so many updates, for one that takes long, as while a level loads, is no silence. Policy: more than a
// key needs to pass through the services.
constexpr unsigned QuietUpdates = 5;
unsigned long long WindowsClock() { return GetTickCount64(); }
ClockFn g_clock = WindowsClock;
constexpr unsigned TellAfter = 120; // updates a settle waits on one thing before the log names it
constexpr uint64_t RateMs = 5000; // `status` tells the pace of the updates over this long, as the pump's line in the log does
constexpr const char* Greeting = "d2r-access test 5"; // the number is this protocol's

struct Held { std::string name; Binding key; const TestCommand::Key* ofGame = nullptr; };
struct Running {
	Command command;
	unsigned number = 0;
	unsigned updates = 0; // it has been under way for
	Binding key{};
	bool kept = false;
	bool down = false;    // its key, for a tap
	unsigned quiet = 0;   // updates in a row, for Settle
	uint64_t quietSince = 0;
	unsigned long long spoken = 0;
	const char* waited = nullptr; // what Settle waited for last
	unsigned waits = 0;           // updates in a row on that
	std::optional<HeldKeyWatch::Walk> walk;
	std::optional<HeldKeyWatch::Quiet> silence;
	std::optional<std::string> outcome; // told at the end of the update
};

ProcessLifetime<TestPipe> g_pipe; // its thread must not be joined as the process ends
std::deque<std::string> g_lines;
std::optional<Running> g_running;
std::vector<Held> g_held;
std::deque<uint64_t> g_updates; // when each began, RateMs back
unsigned g_number = 0, g_refusals = 0, g_lost = 0;
bool g_front = false;
bool g_inConsole = false; // the loader may let an update in while it is in a line of its console

int ModifierCode(Modifier modifier) {
	return modifier == Modifier::Shift ? VK_SHIFT : modifier == Modifier::Control ? VK_CONTROL : modifier == Modifier::Alt ? VK_MENU : 0;
}
// A key that another command holds stays down.
void FeedCode(int code, bool down) {
	if (!down && std::ranges::any_of(g_held, [code](const Held& held) {
		return held.ofGame ? held.ofGame->code == code : ModifierCode(held.key.modifier) == code || static_cast<int>(held.key.key) == code; })) return;
	GameWindow::Feed(code, down);
}
void Feed(Binding key, bool down) {
	FeedCode(ModifierCode(key.modifier), down);
	FeedCode(static_cast<int>(key.key), down);
}

void Finish(std::string outcome) { g_running->outcome = std::move(outcome); }

// The key the action has now, or none for one the player took every key from; nothing for no action.
std::optional<Binding> KeyOf(const D2RL::PluginContext* context, const std::string& name) {
	const auto actions = InputActions::Current(context);
	const auto action = std::ranges::find(actions, name, &BindingStore::Action::id);
	if (action == actions.end()) return std::nullopt;
	const auto& keys = action->current;
	const bool primary = keys.primaryKey != 0;
	return Binding{static_cast<D2RL::Input::Key>(primary ? keys.primaryKey : keys.secondaryKey),
		static_cast<Modifier>(primary ? keys.primaryModifier : keys.secondaryModifier)};
}

std::string Focused() {
	const auto focus = NativeUi::CurrentFocus();
	return focus.widget ? NativeWidgets::ReadName(focus.widget) : std::string{};
}
// The mod's own cursor counts too: a click goes to where it is, and the game's focus may follow an update later.
TestCommand::Others Near() {
	const auto cursor = MenuCursorService::At().widget;
	return TestCommand::Near(PanelState::OpenPanels(), Focused(), cursor ? NativeWidgets::ReadName(cursor) : std::string{}, SituationLook::Alone());
}
// Whether typed letters are for a text: one has the keys, or the cursor is on its box.
bool Text() {
	const auto cursor = MenuCursorService::At().widget;
	return TypingGuard::Active() || KeyboardMenu::Typing() || (cursor && NativeUi::Classify(cursor).kind == UiText::Kind::TextInput);
}

// Whether the cursor is on a character, and the loader itself says that the characters are the test's.
bool OnTestsCharacter(const D2RL::PluginContext* context) {
	return NativeListRows::TwoClicks(MenuCursorService::At().widget) && !SituationGate::Refusal(context);
}
// Over the question whether to delete a character nothing is pressed unless the characters are the test's.
bool DeletesAnothers(const D2RL::PluginContext* context) {
	return std::ranges::find(PanelState::OpenPanels(), DeleteCountdown::Panel) != PanelState::OpenPanels().end() && SituationGate::Refusal(context);
}

bool PostKey(const TestCommand::Key& key, bool down) {
	const HWND window = GameWindow::Window();
	// As a keyboard's own: one press, the scan code, and for a release that it was down before.
	LPARAM what = 1 | static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(key.code), MAPVK_VK_TO_VSC)) << 16;
	if (key.extended) what |= 1 << 24;
	if (!down) what |= static_cast<LPARAM>(0xC0000000);
	FeedCode(key.code, down);
	// Alt is a message of another kind, which can open the window's own menu. The game asks for it (told_keys.h).
	if (key.code == VK_MENU) return window != nullptr;
	return window && PostMessageW(window, down ? WM_KEYDOWN : WM_KEYUP, static_cast<WPARAM>(key.code), what);
}

void Release(const D2RL::PluginContext* context, const Held& held) {
	if (held.ofGame) { (void)PostKey(*held.ofGame, false); return; }
	Feed(held.key, false);
	(void)InputActions::Fire(context, held.name, held.key, false);
}

constexpr const char* Refused = "refused: it could reach other players";
constexpr const char* NotTheTests = "refused: the character is not the test's";

// The key goes down in one update and its action is called in the next, so that InputDirection has seen the press
// before the answer to it is spoken, as with a real key. A tap comes up as that update ends (AfterUpdate), when
// every service has seen it down, and no later: at 7 updates a second another one could make it a held key. It is
// answered after one update more, for what the release does.
void PressAction(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	switch (run.updates) {
	case 1:
		if (std::ranges::find(g_held, run.command.name, &Held::name) != g_held.end()) return Finish("not taken: it is held already");
		if (const auto key = KeyOf(context, run.command.name)) run.key = *key;
		else return Finish("error: no action has that name");
		if (!TestCommand::MayDo(Near(), run.command.name)) return Finish(Refused);
		if (DeletesAnothers(context)) return Finish(NotTheTests);
		Feed(run.key, true);
		return;
	case 2:
		if (!TestCommand::MayDo(Near(), run.command.name)) {
			Feed(run.key, false);
			return Finish(Refused);
		}
		Stopwatch::Mark(context, ("key " + run.command.name).c_str());
		run.kept = InputActions::Fire(context, run.command.name, run.key, true).value_or(false);
		run.down = run.command.verb == Verb::Do;
		if (run.down) return;
		g_held.push_back({run.command.name, run.key});
		break;
	}
	Finish(run.kept ? "done" : "not taken: the key is not the mod's here");
}

// Down and up as in PressAction.
void PressKey(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	const auto* key = TestCommand::FindKey(run.command.name);
	if (!key) return Finish("error: no such key");
	const bool holds = run.command.verb == Verb::Hold;
	if (run.updates == 1) {
		if (std::ranges::find(g_held, run.command.name, &Held::name) != g_held.end()) return Finish("not taken: it is held already");
		if (key->use == TestCommand::Key::Use::Modifier && !holds) return Finish("error: that key is only held");
		const bool text = Text(), row = OnTestsCharacter(context);
		if (!TestCommand::MayPress(TestCommand::Others::None, *key, text, row)) return Finish("refused: no text has the keys");
		if (!TestCommand::MayPress(Near(), *key, text, row)) return Finish(Refused);
		if (DeletesAnothers(context)) return Finish(NotTheTests);
		Stopwatch::Mark(context, ("key " + run.command.name).c_str());
		const bool down = PostKey(*key, true);
		if (down && holds) { g_held.push_back({.name = run.command.name, .ofGame = key}); return; }
		run.down = down;
		if (run.down) return;
		GameWindow::Feed(key->code, false);
		return Finish("not taken: the game has no window");
	}
	if (!run.down) Finish("done");
}

const char* Reason(TestTyping::State state) {
	using State = TestTyping::State;
	switch (state) {
	case State::NoWindow: return "the game has no window";
	case State::NoKey: return "the keyboard has no key for it";
	case State::Swallowed: return "the game made no character of a key";
	case State::Typing: case State::Done: break;
	}
	return "";
}

// Asked again before every letter: what has the keys can change under a text, and the next ones would be orders.
void Type(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (run.command.name.empty()) return Finish("refused: not a text that may be typed");
	if (!TestCommand::MayType(Near(), Text())) {
		const size_t typed = run.updates == 1 ? 0 : TestTyping::Typed();
		TestTyping::Stop();
		return Finish("refused: no text has the keys, after " + std::to_string(typed) + " characters");
	}
	if (run.updates == 1) {
		if (!g_held.empty()) return Finish("not taken: a key is held");
		Stopwatch::Mark(context, "key type");
		if (!TestTyping::Begin(run.command.name)) return Finish("not taken: this is no test");
	}
	const auto state = TestTyping::Next();
	if (state == TestTyping::State::Typing) return;
	if (state == TestTyping::State::Done) return Finish("done");
	Finish("error: after " + std::to_string(TestTyping::Typed()) + " characters " + Reason(state));
}

// What a test waits for while a key is held, when nothing settles.
void Walked() {
	auto& run = *g_running;
	if (!run.walk) {
		const auto distance = TestCommand::Distance(run.command.name);
		if (!distance) return Finish("error: it takes a number of subtiles");
		if (g_held.empty()) return Finish("not taken: no key is held");
		run.walk.emplace(*distance);
	}
	const auto& body = BodyState::Now();
	if (auto answer = run.walk->Next(body.read ? std::optional(HeldKeyWatch::Place{static_cast<int>(body.at.x), static_cast<int>(body.at.y)}) : std::nullopt))
		Finish(std::move(*answer));
}
void Quiet() {
	auto& run = *g_running;
	if (!run.silence) {
		if (g_held.empty()) return Finish("not taken: no key is held");
		// A held arrow of a menu says nothing until it repeats.
		const auto repeat = KeyRepeat::From(KeyRepeat::Read(), true);
		run.silence.emplace(repeat.delayMs + repeat.periodMs + QuietMs);
	}
	if (run.silence->Next(GetTickCount64(), ScreenReader::LastSpoken(), !ScreenReader::Quiet())) Finish("quiet");
}

// Of a tap, whichever kind.
void LetGoOfTap(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (!run.down) return;
	run.down = false;
	if (run.command.verb == Verb::Do) Release(context, {run.command.name, run.key});
	else if (const auto* key = TestCommand::FindKey(run.command.name)) (void)PostKey(*key, false);
}

// What a settle waits for, by name: something under way, or an answer the mod is owed. Null for nothing.
const char* Waited() {
	if (SituationLook::Runs() || SituationService::Underway()) return "set-up";
	if (MovementService::Underway()) return "walk";
	if (!SkillKeyService::Idle()) return "skill-key";
	if (MenuMouse::Busy()) return "mouse";
	if (PlayScreen::Loading()) return "loading";
	return OwedAnswers::First();
}

// A settle that does not end says in the log what keeps it: it has no answer to say it in.
void Tell(const D2RL::PluginContext* context, const char* waited) {
	auto& run = *g_running;
	if (waited != run.waited) { run.waited = waited; run.waits = 0; }
	if (waited && ++run.waits == TellAfter) AsyncLog::InfoF(context, "[test] settle still waits for %s", waited);
}

void Settle(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (!g_held.empty()) return Finish("not taken: a key is held");
	const char* waited = Waited();
	Tell(context, waited);
	// News that only waits for a silence is given one: the pretended line is heard out below.
	const bool news = waited && std::string_view(waited) == OwedAnswers::News;
	const auto spoken = ScreenReader::LastSpoken();
	const uint64_t now = g_clock();
	if ((waited && !news) || spoken != run.spoken || !run.quietSince) { run.quiet = 0; run.quietSince = now; }
	run.spoken = spoken;
	if (++run.quiet < QuietUpdates || now - run.quietSince < QuietMs) return;
	if (!ScreenReader::Quiet()) {
		ScreenReader::HearOut();
		run.quiet = 0; // what waited for the silence has its updates to be said in
		return;
	}
	if (!news) Finish("settled");
}

void NoteUpdate(uint64_t now) {
	g_updates.push_back(now);
	while (now - g_updates.front() > RateMs) g_updates.pop_front();
}
// Told because everything that waits for an update waits longer in a slow game (docs/engine-facts.md#running-behind-other-windows).
std::string Pace() {
	uint64_t longest = 0;
	for (size_t i = 1; i < g_updates.size(); ++i) longest = (std::max)(longest, g_updates[i] - g_updates[i - 1]);
	const uint64_t span = g_updates.back() - g_updates.front();
	char text[80]{};
	std::snprintf(text, sizeof(text), "updates=%.1f/s longest-gap=%llums ", span ? static_cast<double>(g_updates.size() - 1) * 1000.0 / static_cast<double>(span) : 0.0,
		static_cast<unsigned long long>(longest));
	return text;
}

std::string Status(const D2RL::PluginContext* context) {
	std::string panels;
	for (const auto& panel : PanelState::OpenPanels()) panels += (panels.empty() ? "" : ",") + panel;
	char text[160]{};
	std::snprintf(text, sizeof(text), "playing=%d loading=%d front=%d left-out=%u held=%zu ", KeyboardService::Playing() ? 1 : 0,
		PlayScreen::Loading() ? 1 : 0, GameWindow::ReallyInFront() ? 1 : 0, GameWindow::Refusals(), g_held.size());
	const char* waited = Waited();
	return text + std::string("owed=") + (waited ? waited : "none") + " " + Pace() + SituationLook::Words(context).substr(1) + " focus=" + Focused() + " panels=" + panels;
}

constexpr const char* NotOnTheList = "refused: not one of the lines that may be sent";
// Of what changes the game: whether it may begin.
bool MayChange() {
	if (g_running->command.name.empty()) Finish(NotOnTheList);
	else if (!g_held.empty()) Finish("not taken: a key is held");
	else if (Near() != TestCommand::Others::None) Finish(Refused);
	else return true;
	return false;
}

// Sent at the end of an update, when every service is through with it: the loader does it at once, and what it changes
// is another world than the one the services have begun the update with.
void SendToConsole(const D2RL::PluginContext* context) {
	const std::string line = g_running->command.name;
	SituationLook::Begin(context);
	g_inConsole = true;
	const auto sent = LoaderConsole::Run(context, line);
	g_inConsole = false;
	if (sent.refused) {
		SituationLook::End();
		return Finish(std::string("refused: ") + sent.refused);
	}
	char text[160]{};
	std::snprintf(text, sizeof(text), "%s in %.1f ms on thread %lu, ", sent.accepted ? "accepted" : "error: not accepted", sent.ms, GetCurrentThreadId());
	Finish(text + LoaderConsole::State());
}

void Create(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (run.updates == 1) {
		if (!MayChange()) return;
		const auto item = TestCommand::ParseItem(run.command.name);
		if (!item) return Finish(NotOnTheList);
		SituationLook::Begin(context);
		if (const char* why = SituationItems::Ask(context, *item)) {
			SituationLook::End();
			return Finish(std::string("refused: ") + why);
		}
		return;
	}
	if (const auto outcome = SituationItems::Take()) Finish((outcome->made ? "made " : "error: ") + outcome->text);
}

const char* Reason(SituationService::Why why) {
	using Why = SituationService::Why;
	switch (why) {
	case Why::NotPlaying: return "the character is not being played: a menu, a loading screen or no game";
	case Why::Dead: return "the character is dead";
	case Why::Town: return "there is nothing to fight in a town";
	case Why::Guest: return "the game does not run on this computer";
	case Why::Others: return "there are other players, or that can't be told";
	case Why::NoWorld: return "what it needs can't be read";
	case Why::NoSpot: return "no open ground there";
	case Why::UnknownItem: return "the game has no item of that code";
	case Why::UnknownLevel: return "no level has that name";
	case Why::SharedName: return "several levels have that name";
	case Why::Gate: case Why::Console: case Why::Item: case Why::None: break;
	}
	return "";
}

// "made monster brute1 right 10: id=12 at=5235,6143", or what kept it from being made or from showing.
std::string Answer(const std::string& asked, const SituationService::Outcome& outcome) {
	using Result = SituationService::Result;
	const std::string why = outcome.said.empty() ? Reason(outcome.why) : outcome.said;
	const auto& verdict = outcome.verdict;
	if (outcome.result == Result::Made) {
		std::string ids;
		for (const uint32_t id : verdict.ids) ids += (ids.empty() ? "" : ",") + std::to_string(id);
		return "made " + asked + (ids.empty() ? "" : ": id=" + ids + " at=" + std::to_string(verdict.at.first) + "," + std::to_string(verdict.at.second));
	}
	if (outcome.result == Result::NotTaken) return "not taken: another set-up is under way";
	if (outcome.result == Result::Unknown) return "error: " + asked + ": the game ended first";
	if (outcome.result == Result::NotSeen)
		return "error: " + asked + " did not show; before " + std::to_string(verdict.before) + ", now " + std::to_string(verdict.now) + (why.empty() ? "" : "; " + why);
	std::string levels;
	for (const int level : outcome.levels) levels += " " + std::to_string(level);
	return "refused: " + asked + ": " + why + (levels.empty() ? "" : ":" + levels);
}

void Make(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (run.updates == 1) {
		if (!MayChange()) return;
		const auto setup = SituationCommand::Parse(run.command.name);
		if (!setup) return Finish(NotOnTheList);
		if (!SituationService::Ask(context, *setup)) return Finish("not taken: another set-up is under way");
	}
	if (const auto outcome = SituationService::Take()) Finish(Answer(run.command.name, *outcome));
}

// At the end of an update, as SendToConsole, and for the same reason.
void ActOnSetup(const D2RL::PluginContext* context) {
	if (Near() != TestCommand::Others::None) {
		SituationService::Forget();
		return Finish(Refused);
	}
	g_inConsole = true;
	SituationService::Act(context);
	g_inConsole = false;
}

std::string Names(const D2RL::PluginContext* context) {
	std::string names;
	for (const auto& action : InputActions::Current(context)) names += (names.empty() ? "" : " ") + action.id;
	return names;
}

void Step(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	++run.updates;
	switch (run.command.verb) {
	case Verb::Hold: if (TestCommand::FindKey(run.command.name)) return PressKey(context); [[fallthrough]];
	case Verb::Do: return PressAction(context);
	case Verb::Press: return PressKey(context);
	case Verb::Type: return Type(context);
	case Verb::Walked: return Walked();
	case Verb::Quiet: return Quiet();
	case Verb::Settle: return Settle(context);
	case Verb::Status: return Finish(Status(context));
	case Verb::Names: return Finish(Names(context));
	case Verb::Console: (void)MayChange(); return; // and then AfterUpdate sends it
	case Verb::Create: return Create(context);
	case Verb::Make: return Make(context);
	case Verb::Look: return Finish(SituationLook::Now(context));
	case Verb::Release: {
		const auto held = std::ranges::find(g_held, run.command.name, &Held::name);
		if (held == g_held.end()) return Finish("not taken: it is not held");
		const Held let = *held;
		g_held.erase(held);
		Release(context, let);
		return Finish("done");
	}
	case Verb::Unknown: return Finish("error: no such command"); // without the line, which may be anything
	}
}

// The runner has gone: nothing is left held down, and nobody walks on.
void LetGo(const D2RL::PluginContext* context) {
	g_lines.clear();
	if (g_running) LetGoOfTap(context);
	TestTyping::Stop();
	g_running.reset();
	SituationService::Forget();
	SituationItems::Forget();
	SituationLook::End();
	for (const auto& held : std::exchange(g_held, {})) Release(context, held);
	GameWindow::LetGoOfKeys();
	if (MovementService::Underway()) KeyboardService::Post(Play::Command::Stop);
}

// What a test should know about beside its commands.
void Watch(const D2RL::PluginContext* context) {
	if (const bool front = GameWindow::ReallyInFront(); front != g_front) {
		g_front = front;
		AsyncLog::InfoF(context, "[test] the game's window is %s", front ? "in front: its own keys are the player's now" : "behind again");
	}
	if (const unsigned refusals = GameWindow::Refusals(); refusals != g_refusals) {
		g_refusals = refusals;
		AsyncLog::WarnF(context, "[test] left out, for it takes real input: %s (%u so far)", GameWindow::LastRefused(), refusals);
	}
	// A line that is not there would pass for silence.
	if (const unsigned lost = AsyncLog::Lost(); lost != g_lost) {
		AsyncLog::WarnF(context, "[test] the log could not keep up and lost %u lines before this one", lost - g_lost);
		g_lost = lost;
	}
}
}

void Refuse(const D2RL::PluginContext* context, const char* why) noexcept {
	const auto* api = context ? context->GetApi() : nullptr;
	const auto write = api ? D2RL::ApiLogError(api) : nullptr;
	char text[256]{};
	std::snprintf(text, sizeof(text), "[test] test mode does not start: %s", why);
	if (write) write(context, text);
}

bool Register(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return true;
	const auto& asked = TestMode::Asked();
	std::string why = "nothing was asked for";
	if (!asked || !g_pipe.Get().Open(L"d2r-access-test-" + std::wstring(asked->token.begin(), asked->token.end()), why)) {
		Refuse(context, why.c_str());
		return false;
	}
	AsyncLog::InfoF(context, "[test] test mode, with the saves of the mod %s. The real keyboard, pad and pointer are left alone.", asked->mod.c_str());
	StayBehind::Start(context);
	ToldKeys::Start(context);
	LoaderConsole::Start(context);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_pipe.Get().IsOpen()) return;
	if (g_inConsole) return AsyncLog::Warn(context, "[test] the loader let an update in while it was in its console");
	NoteUpdate(GetTickCount64());
	SituationLook::Tick(context);
	SituationService::Tick(context);
	StayBehind::Tick(context);
	Watch(context);
	for (auto& event : g_pipe.Get().Take()) switch (event.kind) {
	case TestPipe::Kind::Connected: g_pipe.Get().Answer(Greeting); break;
	case TestPipe::Kind::Line:      g_lines.push_back(std::move(event.line)); break;
	case TestPipe::Kind::Gone:      LetGo(context); break;
	}
	if (!g_running && !g_lines.empty()) {
		g_running = Running{.command = TestCommand::Parse(g_lines.front()), .number = ++g_number};
		g_lines.pop_front();
		AsyncLog::InfoF(context, "[test] begins %u %s", g_running->number, TestCommand::Shown(g_running->command).c_str());
	}
	if (g_running && !g_running->outcome) Step(context);
}

void UseClock(ClockFn clock) { g_clock = clock ? clock : WindowsClock; }

void AfterUpdate(const D2RL::PluginContext* context) {
	if (!g_running || g_inConsole) return;
	auto& run = *g_running;
	if (run.command.verb == Verb::Console && !run.outcome) SendToConsole(context);
	if (run.command.verb == Verb::Make && !run.outcome) ActOnSetup(context);
	if (run.updates == 2) LetGoOfTap(context);
	TestTyping::AfterUpdate();
	if (!run.outcome) return;
	AsyncLog::InfoF(context, "[test] %u %s: %s", run.number, TestCommand::Shown(run.command).c_str(), run.outcome->c_str());
	g_pipe.Get().Answer(std::to_string(run.number) + " " + *run.outcome);
	g_running.reset();
}

void Unregister() {
	TestTyping::Stop();
	StayBehind::Stop();
	ToldKeys::Stop();
	LoaderConsole::Stop();
	SituationService::Forget();
	SituationItems::Forget();
	SituationLook::End();
	g_pipe.Get().Close();
	g_lines.clear();
	g_running.reset();
	g_held.clear();
	g_updates.clear();
	GameWindow::LetGoOfKeys();
	g_refusals = GameWindow::Refusals();
	g_front = false;
}
}
