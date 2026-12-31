#include "test_driver.h"

#include "act_watch.h"
#include "async_log.h"
#include "binding_store.h"
#include "game_window.h"
#include "input_actions.h"
#include "keyboard_service.h"
#include "menu_mouse.h"
#include "movement_service.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "play_screen.h"
#include "process_lifetime.h"
#include "screen_reader.h"
#include "skill_key_service.h"
#include "test_command.h"
#include "test_mode.h"
#include "test_pipe.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <deque>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::TestDriver {
namespace {
using D2RL::Input::Binding;
using D2RL::Input::Modifier;
using TestCommand::Command;
using TestCommand::Verb;

// How many updates in a row nothing may be under way or said before the mod counts as settled. Nothing signals that
// the game will bring no more: the longest the mod itself waits for an answer in silence is 700 ms (SwapAnswerMs in
// keyboard_service.cpp), and 60 updates are a second at the game's usual pace. Counted in updates, so that a slow
// game gets longer.
constexpr unsigned SettledUpdates = 60;
constexpr const char* Greeting = "d2r-access test 1"; // the number is this protocol's

struct Held { std::string name; Binding key; };
struct Running {
	Command command;
	unsigned number = 0;
	unsigned updates = 0; // it has been under way for
	Binding key{};
	bool kept = false;
	unsigned quiet = 0;   // updates in a row, for Settle
	unsigned long long spoken = 0;
};

ProcessLifetime<TestPipe> g_pipe; // its thread must not be joined as the process ends
std::deque<std::string> g_lines;
std::optional<Running> g_running;
std::vector<Held> g_held;
unsigned g_number = 0, g_refusals = 0;
bool g_front = false;

int ModifierCode(Modifier modifier) {
	return modifier == Modifier::Shift ? VK_SHIFT : modifier == Modifier::Control ? VK_CONTROL : modifier == Modifier::Alt ? VK_MENU : 0;
}
void Feed(Binding key, bool down) {
	GameWindow::Feed(ModifierCode(key.modifier), down);
	GameWindow::Feed(static_cast<int>(key.key), down);
}

void Finish(const D2RL::PluginContext* context, const std::string& outcome) {
	const auto& run = *g_running;
	const std::string word(TestCommand::Word(run.command.verb));
	// The runner reads the log up to this line, and knows that it has all that came of the command.
	AsyncLog::InfoF(context, "[test] %u %s%s%s: %s", run.number, word.c_str(), run.command.name.empty() ? "" : " ", run.command.name.c_str(),
		outcome.c_str());
	g_pipe.Get().Answer(std::to_string(run.number) + " " + outcome);
	g_running.reset();
}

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
bool ReachesOthers() { return TestCommand::ReachesOthers(PanelState::OpenPanels(), Focused()); }

bool PostKey(const TestCommand::Key& key, bool down) {
	const HWND window = GameWindow::Window();
	// As a keyboard's own: one press, the scan code, and for a release that it was down before.
	LPARAM what = 1 | static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(key.code), MAPVK_VK_TO_VSC)) << 16;
	if (key.extended) what |= 1 << 24;
	if (!down) what |= static_cast<LPARAM>(0xC0000000);
	GameWindow::Feed(key.code, down);
	return window && PostMessageW(window, down ? WM_KEYDOWN : WM_KEYUP, static_cast<WPARAM>(key.code), what);
}

void Release(const D2RL::PluginContext* context, const Held& held) {
	Feed(held.key, false);
	(void)InputActions::Fire(context, held.name, held.key, false);
}

constexpr const char* Others = "refused: it could reach other players";

// The key goes down in one update and its action is called in the next, so that InputDirection has seen the press
// before the answer to it is spoken, as with a real key. A tap comes up the update after.
void PressAction(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	switch (run.updates) {
	case 1:
		if (std::ranges::find(g_held, run.command.name, &Held::name) != g_held.end()) return Finish(context, "not taken: it is held already");
		if (const auto key = KeyOf(context, run.command.name)) run.key = *key;
		else return Finish(context, "error: no action has that name");
		if (ReachesOthers()) return Finish(context, Others);
		Feed(run.key, true);
		return;
	case 2:
		if (ReachesOthers()) {
			Feed(run.key, false);
			return Finish(context, Others);
		}
		run.kept = InputActions::Fire(context, run.command.name, run.key, true).value_or(false);
		if (run.command.verb == Verb::Do) return;
		g_held.push_back({run.command.name, run.key});
		break;
	default:
		Release(context, {run.command.name, run.key});
		break;
	}
	Finish(context, run.kept ? "done" : "not taken: the key is not the mod's here");
}

void PressKey(const D2RL::PluginContext* context) {
	const auto* key = TestCommand::FindKey(g_running->command.name);
	if (!key) return Finish(context, "error: no such key");
	if (g_running->updates == 1) {
		if (ReachesOthers() && key->code != VK_ESCAPE) return Finish(context, Others);
		if (PostKey(*key, true)) return;
		GameWindow::Feed(key->code, false);
		return Finish(context, "not taken: the game has no window");
	}
	// Down for a whole update, so that everything that looks at the keys once an update has seen it.
	if (g_running->updates == 2) return;
	(void)PostKey(*key, false);
	Finish(context, "done");
}

bool Resting() {
	return ScreenReader::Quiet() && !MovementService::Underway() && !ActWatch::Owes() && !ActWatch::OwesHop() && SkillKeyService::Idle()
		&& !MenuMouse::Busy() && !PlayScreen::Loading();
}

void Settle(const D2RL::PluginContext* context) {
	auto& run = *g_running;
	if (!g_held.empty()) return Finish(context, "not taken: a key is held");
	const auto spoken = ScreenReader::LastSpoken();
	run.quiet = Resting() && spoken == run.spoken ? run.quiet + 1 : 0;
	run.spoken = spoken;
	if (run.quiet >= SettledUpdates) Finish(context, "settled");
}

std::string Status() {
	std::string panels;
	for (const auto& panel : PanelState::OpenPanels()) panels += (panels.empty() ? "" : ",") + panel;
	char text[160]{};
	std::snprintf(text, sizeof(text), "playing=%d loading=%d front=%d left-out=%u held=%zu ", KeyboardService::Playing() ? 1 : 0,
		PlayScreen::Loading() ? 1 : 0, GameWindow::ReallyInFront() ? 1 : 0, GameWindow::Refusals(), g_held.size());
	return text + ("focus=" + Focused()) + " panels=" + panels;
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
	case Verb::Do:
	case Verb::Hold: return PressAction(context);
	case Verb::Press: return PressKey(context);
	case Verb::Settle: return Settle(context);
	case Verb::Status: return Finish(context, Status());
	case Verb::Names: return Finish(context, Names(context));
	case Verb::Release: {
		const auto held = std::ranges::find(g_held, run.command.name, &Held::name);
		if (held == g_held.end()) return Finish(context, "not taken: it is not held");
		Release(context, *held);
		g_held.erase(held);
		return Finish(context, "done");
	}
	case Verb::Unknown: return Finish(context, "error: no such command"); // without the line, which may be anything
	}
}

// The runner has gone: nothing is left held down, and nobody walks on.
void LetGo(const D2RL::PluginContext* context) {
	g_lines.clear();
	if (g_running && g_running->command.verb == Verb::Do && g_running->updates > 1) Release(context, {g_running->command.name, g_running->key});
	if (const auto* key = g_running && g_running->command.verb == Verb::Press ? TestCommand::FindKey(g_running->command.name) : nullptr)
		(void)PostKey(*key, false);
	g_running.reset();
	for (const auto& held : g_held) Release(context, held);
	g_held.clear();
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
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_pipe.Get().IsOpen()) return;
	Watch(context);
	for (auto& event : g_pipe.Get().Take()) switch (event.kind) {
	case TestPipe::Kind::Connected: g_pipe.Get().Answer(Greeting); break;
	case TestPipe::Kind::Line:      g_lines.push_back(std::move(event.line)); break;
	case TestPipe::Kind::Gone:      LetGo(context); break;
	}
	if (!g_running && !g_lines.empty()) {
		g_running = Running{.command = TestCommand::Parse(g_lines.front()), .number = ++g_number};
		g_lines.pop_front();
	}
	if (g_running) Step(context);
}

void Unregister() {
	g_pipe.Get().Close();
	g_lines.clear();
	g_running.reset();
	g_held.clear();
	GameWindow::LetGoOfKeys();
	g_refusals = GameWindow::Refusals();
	g_front = false;
}
}
