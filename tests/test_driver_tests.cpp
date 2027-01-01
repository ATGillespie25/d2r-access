// Test mode's hands (test_driver.h) from the pipe to the action's callback, with the real key registry (input_actions)
// and a stand-in for the loader and the game. "off" is every player's game: nothing is opened. "serve" is the stand-in
// alone, for the tests of tools/background_run: a window, a log and the driver, until the window is closed. It can also
// try to come to the front, for tests/background_front_tests.py, but only on a desktop that is not the player's.
#include "async_log.h"
#include "body_state.h"
#include "game_window.h"
#include "input_actions.h"
#include "keyboard_menu.h"
#include "keyboard_service.h"
#include "loader_console.h"
#include "menu_cursor_service.h"
#include "menu_mouse.h"
#include "movement_service.h"
#include "owed_answers.h"
#include "native_list_rows.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "panel_state.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "situation_items.h"
#include "situation_look.h"
#include "situation_service.h"
#include "skill_key_service.h"
#include "stand_in_menus.h"
#include "stay_behind.h"
#include "test_driver.h"
#include "test_mode.h"
#include "test_support.h"
#include "test_typing.h"
#include "told_keys.h"
#include "typing_guard.h"

#include <windows.h>

#include <share.h>

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace D2RAccess;

namespace {
std::vector<std::string> g_log, g_panels;
std::string g_focus, g_cursor;
unsigned g_lost = 0;
bool g_walking = false, g_talking = false, g_playing = true;
int g_heardOut = 0; // how often the pretended reader was told that it has finished
unsigned long long g_spoken = 0;
unsigned long long g_clock = 0; // for the silence, where a check is about many updates in little time
std::vector<Play::Command> g_posted;
// The loader's console and its items.
std::vector<std::string> g_console;
const char* g_consoleRefuses = nullptr;
bool g_accepts = true, g_nested = false, g_starts = false, g_watched = false;
int g_asked = 0;
std::optional<SituationItems::Outcome> g_made;
// Set-ups.
std::vector<SituationCommand::Setup> g_setups;
std::optional<SituationService::Outcome> g_outcome;
int g_acted = 0;
bool g_alone = false, g_textHasKeys = false;
BodyState::Reading g_body;
bool g_underway = false, g_serving = false;
}

namespace D2RAccess {
namespace AsyncLog {
void Info(const D2RL::PluginContext*, const char* text) noexcept { g_log.emplace_back(text); }
void InfoF(const D2RL::PluginContext*, const char* format, ...) noexcept {
	char text[1024]{};
	va_list args;
	va_start(args, format);
	std::vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	g_log.emplace_back(text);
}
void WarnF(const D2RL::PluginContext*, const char* format, ...) noexcept {
	char text[1024]{};
	va_list args;
	va_start(args, format);
	std::vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	g_log.emplace_back(text);
}
}
void AsyncLog::Warn(const D2RL::PluginContext*, const char* text) noexcept { g_log.emplace_back(text); }
namespace LoaderConsole {
void Start(const D2RL::PluginContext*) { g_starts = true; }
void Stop() noexcept {}
Sent Run(const D2RL::PluginContext* context, const std::string& line) {
	if (g_consoleRefuses) return {.refused = g_consoleRefuses};
	g_console.push_back(line);
	if (g_nested) { TestDriver::Tick(context); TestDriver::AfterUpdate(context); }
	return {.accepted = g_accepts, .ms = 1.5};
}
std::string State() { return "debug=0 mod=1"; }
}
namespace SituationItems {
const char* Ask(const D2RL::PluginContext*, const TestCommand::Item&) { ++g_asked; return nullptr; }
std::optional<Outcome> Take() { return std::exchange(g_made, std::nullopt); }
void Forget() {}
}
namespace SituationLook {
std::string Now(const D2RL::PluginContext*) { return "level=1"; }
void Begin(const D2RL::PluginContext*) { g_watched = true; }
void Tick(const D2RL::PluginContext*) {}
bool Runs() { return g_watched; }
bool Alone() { return g_alone; }
void End() { g_watched = false; }
std::string Words(const D2RL::PluginContext*) { return " level=1 enemies=0"; }
}
namespace SituationService {
bool Ask(const D2RL::PluginContext*, const SituationCommand::Setup& setup) {
	if (g_underway) return false;
	g_setups.push_back(setup);
	g_underway = true;
	// The stand-in of the runner's tests makes everything at once, but for `dead`, which never shows.
	if (g_serving) g_outcome = Outcome{.result = setup.kind == SituationCommand::Kind::Dead ? Result::NotSeen : Result::Made};
	return true;
}
bool Underway() { return g_underway; }
std::optional<Outcome> Take() {
	auto outcome = std::exchange(g_outcome, std::nullopt);
	if (outcome) g_underway = false;
	return outcome;
}
void Tick(const D2RL::PluginContext*) {}
void Act(const D2RL::PluginContext*) { ++g_acted; }
void Forget() { g_underway = false; g_outcome.reset(); }
}
namespace AsyncLog { unsigned Lost() noexcept { return g_lost; } }
namespace OwedAnswers { const char* g_owed = nullptr; const char* First() { return g_owed; } }
namespace BodyState { const Reading& Now() { return g_body; } }
namespace KeyboardMenu { bool Typing() { return false; } }
namespace TypingGuard { bool Active() { return g_textHasKeys; } }
namespace KeyboardService { bool Playing() { return g_playing; } void Post(Play::Command command) { g_posted.push_back(command); } }
namespace MenuCursorService { const MenuCursor::Place& At() { static MenuCursor::Place at; at.widget = g_cursor.empty() ? 0u : 3u; return at; } }
namespace MenuMouse { bool Busy() { return false; } }
namespace MovementService { bool Underway() { return g_walking; } }
namespace NativeUi { Type Classify(uintptr_t) { return {.kind = g_cursor == "Name" ? UiText::Kind::TextInput : UiText::Kind::Other}; } Focus CurrentFocus() { return {1, g_focus.empty() ? 0u : 2u}; } }
namespace NativeListRows { bool TwoClicks(uintptr_t) { return g_cursor == "ListItem0"; } }
namespace NativeWidgets { std::string ReadName(uintptr_t widget) { return widget == 3 ? g_cursor : g_focus; } }
namespace News { void Note(Fact) {} }
namespace PanelState { const std::vector<std::string>& OpenPanels() { return g_panels; } bool IsOpen(std::string_view) { return false; } }
namespace PlayScreen { bool Loading() { return false; } }
namespace ScreenReader { bool Quiet() { return !g_talking; } unsigned long long LastSpoken() { return g_spoken; } void HearOut() { ++g_heardOut; g_talking = false; } }
namespace SkillKeyService { bool Idle() { return true; } }
}

namespace {
using namespace D2RL::Input;

// The loader: hands out handles and says which key each action has.
std::map<ActionHandle, Binding> g_bindings;
Result __cdecl RegisterAction(const D2RL::PluginContext*, const ActionRegistration* action, ActionHandle* handle) noexcept {
	*handle = g_bindings.size() + 1;
	g_bindings[*handle] = action->defaultPrimary;
	return Result::Success;
}
Result __cdecl UnregisterAction(const D2RL::PluginContext*, ActionHandle handle) noexcept { g_bindings.erase(handle); return Result::Success; }
Result __cdecl GetBinding(const D2RL::PluginContext*, ActionHandle handle, BindingSlot slot, Binding* binding) noexcept {
	*binding = slot == BindingSlot::Primary ? g_bindings[handle] : Binding{};
	return Result::Success;
}
const D2RL::InputService input{D2RL::InputServiceSize, D2RL::InputService::AbiVersion, RegisterAction, UnregisterAction, GetBinding};

void Error(const D2RL::PluginContext*, const char* text) noexcept { g_log.emplace_back(text); }
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .logInfo = Error, .logWarn = Error, .logError = Error};
D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

struct Call { std::string id; ActionEventKind kind; bool keyDown, controlDown; };
std::vector<Call> g_calls;
bool g_keeps = true;
ActionResult __cdecl Called(const D2RL::PluginContext*, const ActionEvent* event, void* id) noexcept {
	g_calls.push_back({static_cast<const char*>(id), event->kind, GameWindow::KeyDown(static_cast<int>(event->binding.key)), GameWindow::KeyDown(VK_CONTROL)});
	return g_keeps ? ActionResult::Handled : ActionResult::Ignored;
}
void Add(const char* id, Key key, Modifier modifier) {
	ActionRegistration action{};
	action.logicalId = id;
	action.defaultPrimary = {key, modifier};
	action.callback = Called;
	action.userData = const_cast<char*>(id);
	ActionHandle handle = 0;
	Check(InputActions::Register(&input, &context, &action, &handle) == Result::Success, "an action");
}

constexpr const wchar_t* Path = L"\\\\.\\pipe\\d2r-access-test-";
bool Within(const std::function<bool()>& done) {
	for (const auto end = GetTickCount64() + 5000; GetTickCount64() < end; Sleep(1)) if (done()) return true;
	return done();
}
bool Logged(std::string_view part) {
	for (const auto& line : g_log) if (line.find(part) != std::string::npos) return true;
	return false;
}

// One update of the game. `during` is a service between the two rows of the driver, as every other one is.
void Update(const std::function<void()>& during = {}) {
	TestDriver::Tick(&context);
	if (during) during();
	TestDriver::AfterUpdate(&context);
}

class Runner {
public:
	explicit Runner(const std::wstring& path) {
		Check(Within([&] { return (pipe_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr)) != INVALID_HANDLE_VALUE; }), "the runner gets in");
		Check(Next() == "d2r-access test 5", "and is greeted");
	}
	~Runner() { CloseHandle(pipe_); }
	void Send(const std::string& line) {
		DWORD written = 0;
		Check(WriteFile(pipe_, (line + "\n").c_str(), static_cast<DWORD>(line.size() + 1), &written, nullptr), "a line is sent");
	}
	// The next line back, with the game running meanwhile.
	std::string Next(const std::function<void()>& during = {}) {
		Check(Within([&] {
			Update(during);
			DWORD there = 0, got = 0;
			if (PeekNamedPipe(pipe_, nullptr, 0, nullptr, &there, nullptr) && there) {
				std::string text(there, '\0');
				if (ReadFile(pipe_, text.data(), there, &got, nullptr)) back_ += text;
			}
			return back_.find('\n') != std::string::npos;
		}), "an answer comes");
		const auto end = back_.find('\n');
		const auto line = back_.substr(0, end);
		back_.erase(0, end + 1);
		return line;
	}
	std::string Ask(const std::string& line) { Send(line); return Next(); }
private:
	HANDLE pipe_ = INVALID_HANDLE_VALUE;
	std::string back_;
};

DWORD Handles() {
	DWORD count = 0;
	(void)GetProcessHandleCount(GetCurrentProcess(), &count);
	return count;
}

void Off() {
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Add("act", Key::F, Modifier::None);
	const DWORD handles = Handles();
	Check(TestDriver::Register(&context), "without the variable it starts, by doing nothing");
	Check(Handles() == handles, "no pipe, no thread and no other handle is opened");
	for (int i = 0; i < 10; ++i) Update();
	Check(Handles() == handles && g_calls.empty() && g_log.empty() && GameWindow::Refusals() == 0, "and nothing is ever done, or said");
	Check(!g_starts && g_console.empty() && !g_asked && g_setups.empty() && !g_acted, "nor is the loader's console looked for or used");
	WIN32_FIND_DATAW found{};
	const HANDLE find = FindFirstFileW(L"\\\\.\\pipe\\*", &found);
	Check(find != INVALID_HANDLE_VALUE, "the pipes of this computer can be listed");
	const std::wstring own = L"d2r-access-test-";
	size_t pipes = 0;
	do pipes += std::wstring_view(found.cFileName).starts_with(own); while (FindNextFileW(find, &found));
	FindClose(find);
	std::printf("pipes of a test on this computer: %zu\n", pipes); // another run's may be there; ours would be a handle above
	TestDriver::Unregister();
}

// What the message queue has, as the game's loop takes it: keys become characters.
std::string Taken(HWND window, std::vector<WPARAM>* keys = nullptr) {
	std::string text;
	for (MSG message{}; PeekMessageW(&message, window, 0, 0, PM_REMOVE);) {
		if (message.message == WM_KEYDOWN && keys) keys->push_back(message.wParam);
		if (message.message == WM_CHAR) text += static_cast<char>(message.wParam);
		else TranslateMessage(&message);
	}
	return text;
}

// The keys of the game that are held, and typed text.
void Keys(Runner& runner, HWND window) {
	(void)Taken(window);
	Check(runner.Ask("press 1").ends_with(" done") && runner.Ask("press i").ends_with(" done"), "the belt's keys and the inventory's are pressed");
	std::vector<WPARAM> keys;
	(void)Taken(window, &keys);
	Check(keys == std::vector<WPARAM>{'1', 'I'}, "as messages too");
	Check(runner.Ask("press shift").find("only held") != std::string::npos, "Shift alone is nothing to press");

	g_calls.clear();
	Check(runner.Ask("hold shift").ends_with(" done") && GameWindow::KeyDown(VK_SHIFT) && runner.Ask("hold shift").find("held already") != std::string::npos, "but it can be held, once");
	Check(runner.Ask("do act").ends_with(" done") && GameWindow::KeyDown(VK_SHIFT), "while an action is pressed");
	Check(runner.Ask("hold ctrl").ends_with(" done") && runner.Ask("do jump-exit-nearest").ends_with(" done") && GameWindow::KeyDown(VK_CONTROL), "and stays down when an action that has it too comes up");
	Check(runner.Ask("release ctrl").ends_with(" done") && runner.Ask("release shift").ends_with(" done") && !GameWindow::KeyDown(VK_SHIFT) && !GameWindow::KeyDown(VK_CONTROL), "until it is let go");

	Check(runner.Ask("walked 5").find("no key is held") != std::string::npos && runner.Ask("quiet").find("no key is held") != std::string::npos, "without a held key a test settles");
	(void)Taken(window);
	g_body = {.read = true, .at = {100, 100}};
	Check(runner.Ask("hold up").ends_with(" done") && GameWindow::KeyDown(VK_UP), "an arrow is held");
	runner.Send("walked 5");
	Check(runner.Next([] { g_body.at.y -= 1; }).find(" walked 5 from 100,") != std::string::npos, "until the character has walked");
	Check(runner.Ask("walked 5").find(" stands after 0 from ") != std::string::npos, "or stands");
	Check(runner.Ask("walked far").find("a number") != std::string::npos, "a distance is a number");
	g_talking = false;
	Check(runner.Ask("quiet").ends_with(" quiet"), "or is silent");
	Check(runner.Ask("release up").ends_with(" done") && !GameWindow::KeyDown(VK_UP), "and let go");
	keys.clear();
	(void)Taken(window, &keys);
	Check(keys == std::vector<WPARAM>{VK_UP}, "the game had one press of it");

	// A text goes where a text has the keys, and nowhere else.
	g_log.clear();
	g_cursor = "Name";
	std::string typed;
	const auto type = [&](const std::string& text) {
		typed.clear();
		runner.Send("type " + text);
		return runner.Next([&] { typed += Taken(window); });
	};
	Check(type("Anna B_2, x").ends_with(" done") && typed == "Anna B_2, x", "a text is typed with its capitals, letter after letter");
	Check(!Logged("Anna") && !GameWindow::KeyDown(VK_SHIFT) && !GameWindow::KeyDown('A'), "it is not in the log, and no key stays down");
	typed.clear();
	runner.Send("type abc");
	Check(runner.Next([&] { typed += Taken(window); if (typed == "ab") g_cursor.clear(); }).find("after 2 characters") != std::string::npos && typed == "ab", "it stops as the box loses the keys");
	g_cursor = "Name";
	runner.Send("type abc");
	Check(runner.Next().find("made no character") != std::string::npos && !GameWindow::KeyDown('A'), "a game that takes no keys is told of");
	(void)Taken(window);
	for (const char* order : {"/players 8", "a/b", "a`b", "semi;colon"}) Check(type(order).find("refused") != std::string::npos && typed.empty(), "what might be an order is not typed");
	Check(runner.Ask("press backspace").ends_with(" done"), "a text can be changed");
	g_cursor.clear();
	Check(runner.Ask("press delete").find("no text has the keys") != std::string::npos, "and only a text");
	g_cursor = "ListItem0";
	context.activeMod = "another";
	Check(runner.Ask("press delete").find("refused") != std::string::npos, "nor a character, when the loader runs another mod than the test's");
	g_panels = {"MainMenuPanel", "DeleteCharacterModal"};
	Check(runner.Ask("press enter").find("refused") != std::string::npos && runner.Ask("hold skill-four").find("refused") != std::string::npos, "and no deletion is agreed to there");
	context.activeMod = "d2ra-test";
	Check(runner.Ask("press enter").ends_with(" done"), "with the test's own it is");
	g_panels.clear();
	Check(runner.Ask("press delete").ends_with(" done") && runner.Ask("press backspace").find("refused") != std::string::npos, "and the test's character can be asked about");
	context.activeMod = nullptr;
	g_cursor.clear();
	(void)Taken(window);

	g_panels = {"HUDPanel", "ChatPanel"};
	g_textHasKeys = true;
	Check(type("hello").find("refused") != std::string::npos && typed.empty(), "nothing is typed in a chat that others may read");
	g_alone = true;
	Check(type("hello").ends_with(" done") && typed == "hello" && runner.Ask("press enter").ends_with(" done"), "alone in the game it is");
	Check(runner.Ask("do act").find("refused") != std::string::npos, "the loader calls no action there");
	g_panels = {"HUDPanel", "ChatPanel", "TradeLayout"};
	Check(type("hello").find("refused") != std::string::npos && runner.Ask("press enter").find("refused") != std::string::npos, "nor with a trade beside it");
	g_alone = g_textHasKeys = false;
	g_panels.clear();
	(void)Taken(window);
	g_log.clear();
	g_calls.clear();
}

void On() {
	char token[33]{};
	std::snprintf(token, sizeof(token), "%032lx", GetCurrentProcessId());
	const std::string value = std::string("d2ra-test/") + token;
	SetEnvironmentVariableA("D2R_ACCESS_TEST", value.c_str());
	TestMode::Read();
	Add("act", Key::F, Modifier::None);
	Add("jump-exit-nearest", Key::L, Modifier::Control);
	Add("walk", Key::W, Modifier::None);
	Add("skill-four", Key::A, Modifier::None);
	Add("keyboard-target-next", Key::Tab, Modifier::None);
	Check(TestDriver::Register(&context), "it starts");
	const std::wstring path = Path + std::wstring(token, token + 32);
	{
		Runner runner(path);
		Check(runner.Ask("names") == "1 act jump-exit-nearest walk skill-four keyboard-target-next", "it says what it can do");

		Check(runner.Ask("do jump-exit-nearest") == "2 done", "an action is done");
		Check(g_calls.size() == 2 && g_calls[0].kind == ActionEventKind::Pressed && g_calls[0].keyDown && g_calls[0].controlDown, "its key and modifier are down as it is called");
		Check(g_calls[1].kind == ActionEventKind::Released && !g_calls[1].keyDown && !g_calls[1].controlDown, "and up again after");
		Check(Logged("[test] begins 2 do jump-exit-nearest") && Logged("[test] 2 do jump-exit-nearest: done"), "the log says where its lines begin and end");

		// What the services make of a key in the same update stands in the log between the two.
		g_log.clear();
		std::vector<bool> seen;
		runner.Send("do act");
		Check(runner.Next([&] {
			seen.push_back(GameWindow::KeyDown('F'));
			if (seen.back()) g_log.emplace_back("[speech] interrupts: an answer");
		}) == "3 done", "an action the readers answer");
		const auto line = [](std::string_view part) { return std::ranges::find_if(g_log, [&](const std::string& each) { return each.find(part) != std::string::npos; }) - g_log.begin(); };
		Check(line("begins 3") < line("an answer") && line("an answer") < line("3 do act: done"), "the answer to a key is between its beginning and its end");
		Check(std::ranges::count(seen, true) == 2 && !seen.back(), "each service sees a tapped key down in two updates, and then up");
		g_log.clear();
		g_calls.clear();

		g_calls.clear();
		g_keeps = false;
		Check(runner.Ask("do act").starts_with("4 not taken"), "a key the mod leaves to the game is told");
		g_keeps = true;
		Check(runner.Ask("do nothing-such").starts_with("5 error"), "and a name nobody has");

		g_log.clear();
		Check(runner.Ask("type hunter2").starts_with("6 refused"), "text is typed only where a text has the keys");
		Check(Logged("type 7 characters"), "the log has its length");
		Check(runner.Ask("hunter2").starts_with("7 error"), "whatever it is");
		Check(!Logged("hunter2"), "and is never in the log");

		g_calls.clear();
		Check(runner.Ask("hold walk") == "8 done" && g_calls.size() == 1 && GameWindow::KeyDown('W'), "a key can be held");
		Check(runner.Ask("settle").starts_with("9 not taken"), "and nothing settles meanwhile");
		Check(runner.Ask("release walk") == "10 done" && g_calls.size() == 2 && !GameWindow::KeyDown('W'), "until it is let go");
		Check(runner.Ask("release walk").starts_with("11 not taken"), "once");

		g_calls.clear();
		for (const char* panel : {"D2RLoaderMultiplayerPanel", "PartyPanel", "TradeLayout", "ChatPanel"}) {
			g_panels = {panel};
			Check(runner.Ask("do act").find("refused") != std::string::npos && runner.Ask("press enter").find("refused") != std::string::npos, std::string("nothing is pressed over ") + panel);
		}
		g_panels = {"MainMenuPanel"};
		g_focus = "TCP";
		Check(runner.Ask("press space").find("refused") != std::string::npos, "nor on the button of the multiplayer window");
		Check(runner.Ask("press enter").find("refused") != std::string::npos && runner.Ask("do act").find("refused") != std::string::npos
			&& runner.Ask("do skill-four").find("refused") != std::string::npos && runner.Ask("hold skill-four").find("refused") != std::string::npos, "whatever would press it");
		const auto status = runner.Ask("status");
		Check(status.find("focus=TCP panels=MainMenuPanel") != std::string::npos, "the runner can see why");
		Check(status.find(" owed=none ") != std::string::npos, "and that nothing is owed");
		Check(status.find(" updates=") != std::string::npos && status.find("/s longest-gap=") != std::string::npos, "and how fast the game goes");
		Check(g_calls.empty(), "no action was called");
		Check(runner.Ask("do keyboard-target-next").ends_with(" done") && g_calls.size() == 2, "the cursor can leave it");
		Check(runner.Ask("press tab").find("no window") != std::string::npos, "with the game's keys too");
		g_calls.clear();
		g_focus = "ListItem0";
		g_cursor = "TCP";
		Check(runner.Ask("press enter").find("refused") != std::string::npos && runner.Ask("do skill-four").find("refused") != std::string::npos, "the mod's cursor on it is enough");
		g_cursor.clear();
		// The cursor comes to it between the two updates of a key.
		runner.Send("do skill-four");
		Check(runner.Next([] { if (GameWindow::KeyDown('A')) g_cursor = "TCP"; }).find("refused") != std::string::npos && g_calls.empty() && !GameWindow::KeyDown('A'), "it is asked again before the action");
		g_cursor.clear();
		g_panels.clear();
		g_focus.clear();

		// The game's own keys go to its window as messages, and to nobody else's.
		Check(runner.Ask("press enter").find("no window") != std::string::npos && !GameWindow::KeyDown(VK_RETURN), "no window, no key");
		const HWND window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, -32000, -32000, 64, 48, nullptr, nullptr, nullptr, nullptr);
		ShowWindow(window, SW_SHOWNOACTIVATE);
		Check(runner.Ask("press left").ends_with(" done"), "with one it is pressed");
		MSG down{}, up{};
		Check(PeekMessageW(&down, window, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE) && PeekMessageW(&up, window, WM_KEYUP, WM_KEYUP, PM_REMOVE), "as messages, down and up");
		Check(down.wParam == VK_LEFT && down.lParam == 0x014B0001 && up.lParam == static_cast<LPARAM>(0xC14B0001), "just as Windows makes them");
		Check(runner.Ask("press n").find("no such key") != std::string::npos, "only the keys on the list can be pressed");
		Keys(runner, window);
		DestroyWindow(window);

		// Settling waits for what is under way, not for a time.
		g_walking = true;
		runner.Send("settle");
		for (int i = 0; i < 300; ++i) Update();
		g_walking = false;
		Check(!Logged("settle: settled"), "a walk is waited for, however long");
		// One update each millisecond by the test's clock, though the computer is so busy that they take longer.
		g_clock = GetTickCount64();
		TestDriver::UseClock([] { return g_clock; });
		g_talking = true;
		for (int i = 0; i < 300; ++i) Update([i] { if (i == 150) Sleep(400); if (i) ++g_clock; });
		Check(!Logged("settle: settled") && !g_heardOut, "a fast game's many updates are not silence yet, and a phrase begun takes its time");
		TestDriver::UseClock(nullptr);
		Check(runner.Next().ends_with(" settled") && g_heardOut == 1, "with nothing else under way it isn't waited out, and then it is settled");
		// What waited for the silence is said, and counts as anything said does.
		g_talking = true;
		g_heardOut = 0;
		runner.Send("settle");
		while (!g_heardOut) Update([] { Sleep(20); });
		g_spoken = GetTickCount64();
		g_talking = true;
		Check(runner.Next([] { Sleep(20); }).ends_with(" settled") && g_heardOut == 2, "a line that comes of the silence is settled in its turn");
		// A slow game's, at as many updates as the first live run made, and one at its full pace.
		for (const DWORD frame : {143u, 16u}) {
			const auto began = GetTickCount64();
			runner.Send("settle");
			const bool settled = runner.Next([frame] { Sleep(frame); }).ends_with(" settled");
			const auto took = GetTickCount64() - began;
			Check(settled && took >= 300 && took < 1500, "at 7 updates a second as at 60, it takes the silence and little more");
		}
		// An answer the mod is owed is waited for however long, and the log says which.
		g_log.clear();
		OwedAnswers::g_owed = "equip";
		Check(runner.Ask("status").find(" owed=equip ") != std::string::npos, "`status` names what is owed");
		runner.Send("settle");
		for (int i = 0; i < 200; ++i) Update([] { Sleep(5); });
		OwedAnswers::g_owed = nullptr;
		Check(!Logged("settle: settled"), "something owed for long holds it");
		Check(std::ranges::count(g_log, std::string("[test] settle still waits for equip")) == 1, "and is named once");
		Check(runner.Next().ends_with(" settled"), "then it settles");
		// News waits for a silence, so the pretended line is heard out for it.
		OwedAnswers::g_owed = OwedAnswers::News;
		g_talking = true;
		g_heardOut = 0;
		g_log.clear();
		runner.Send("settle");
		while (!g_heardOut) Update([] { Sleep(20); });
		for (int i = 0; i < 40; ++i) Update([] { Sleep(10); });
		OwedAnswers::g_owed = nullptr;
		Check(!Logged("settle: settled"), "but it isn't settled till the news is said");
		Check(runner.Next().ends_with(" settled"), "and then it is");
		g_log.clear();
		runner.Send("settle");
		for (int i = 0; i < 3; ++i) Update([] { Sleep(500); });
		Check(!Logged("settle: settled"), "a few updates that took long are no silence");
		Check(runner.Next().ends_with(" settled"), "the next ones are");

		// The loader's console, at the end of an update.
		Check(g_starts, "the loader's console was looked for");
		g_log.clear();
		runner.Send("console cheat sethealth 20");
		std::optional<size_t> during; // in the update in which the command begins
		Check(runner.Next([&] { if (!during && Logged("[test] begins")) during = g_console.size(); }).find(" accepted in 1.5 ms on thread ") != std::string::npos && g_console == std::vector<std::string>{"cheat sethealth 20"},
			"a line on the list is sent, once");
		Check(during == 0u && Logged("console cheat sethealth 20: accepted"), "when every service has had its turn");
		runner.Send("settle");
		for (int i = 0; i < 8; ++i) Update([] { Sleep(200); });
		Check(!Logged("settle: settled"), "settling waits for what comes of it");
		g_watched = false;
		Check(runner.Next().ends_with(" settled"), "and no longer");
		g_accepts = false;
		Check(runner.Ask("console help").find(" error: not accepted") != std::string::npos, "the loader's no is an error");
		g_accepts = true;
		g_nested = true;
		g_log.clear();
		Check(runner.Ask("console help").find(" accepted") != std::string::npos && g_console.size() == 3 && Logged("let an update in"), "an update inside the call does nothing, and is told");
		g_nested = false;
		g_consoleRefuses = "it is off";
		Check(runner.Ask("console help").ends_with(" refused: it is off") && !g_watched, "a refusal says why");
		g_consoleRefuses = nullptr;
		g_log.clear();
		Check(runner.Ask("console god").find("refused: not one of the lines") != std::string::npos && !Logged("god"), "a line that isn't on the list goes nowhere, not even into the log");
		g_panels = {"PartyPanel"};
		Check(runner.Ask("console help").find("other players") != std::string::npos && runner.Ask("create normal cst bag").find("other players") != std::string::npos, "nor does any with others near");
		g_panels.clear();
		Check(g_console.size() == 3 && !g_asked, "none of these reached the loader");
		g_log.clear();
		runner.Send("create normal cst bag");
		for (int i = 0; i < 20; ++i) Update([] { Sleep(1); });
		Check(g_asked == 1 && !Logged("cst bag: "), "an item is asked for once, and waited for");
		g_made = SituationItems::Outcome{true, "id=5"};
		Check(runner.Next().ends_with(" made id=5"), "until it is made");
		runner.Send("create normal cst bag");
		Check(runner.Next([] { if (g_asked == 2) g_made = SituationItems::Outcome{false, "no room"}; }).ends_with(" error: no room"), "or not");
		Check(runner.Ask("create good cst bag").find("refused: not one") != std::string::npos && g_asked == 2, "one that makes no sense isn't asked for");
		Check(runner.Ask("look").ends_with(" level=1"), "the test can look around");
		g_watched = false;

		runner.Send("make life 48");
		for (int i = 0; i < 20; ++i) Update([] { Sleep(1); });
		Check(g_setups.size() == 1 && g_setups[0].kind == SituationCommand::Kind::Life && g_acted > 0 && !Logged("make life 48: "),
			"a set-up is asked for once, acts at the end of an update, and is waited for");
		g_outcome = SituationService::Outcome{.result = SituationService::Result::Made, .verdict = {.ids = {4, 5}, .at = {7, 8}}};
		Check(runner.Next().ends_with(" made life 48: id=4,5 at=7,8"), "made, with what is new");
		runner.Send("make life 48");
		Check(runner.Next([] { if (g_underway && g_setups.size() == 2) g_outcome = SituationService::Outcome{.result = SituationService::Result::NotSeen, .verdict = {.before = 93, .now = 93}}; })
			.ends_with(" error: life 48 did not show; before 93, now 93"), "or not seen, with what was read");
		runner.Send("make clear");
		Check(runner.Next([] { if (g_underway && g_setups.size() == 3) g_outcome = SituationService::Outcome{.result = SituationService::Result::Refused, .why = SituationService::Why::Town}; })
			.ends_with(" refused: clear: there is nothing to fight in a town"), "or refused, with why");
		g_panels = {"PartyPanel"};
		Check(runner.Ask("make dead").find("other players") != std::string::npos && g_setups.size() == 3, "none with others near");
		g_panels.clear();
		Check(runner.Ask("make god").find("refused: not one of the lines") != std::string::npos && g_setups.size() == 3, "nor what is no set-up");
		Check(runner.Ask("status").find(" level=1 enemies=0 focus=") != std::string::npos, "status tells of the game too");

		g_lost = 7;
		Update();
		Check(Logged("lost 7 lines"), "what the log lost is told");

		Check(runner.Ask("hold walk").ends_with(" done") && runner.Ask("hold act").ends_with(" done"), "keys are held once more");
		g_walking = true;
	}
	Check(Within([] { Update(); return !g_posted.empty(); }) && g_posted[0] == Play::Command::Stop, "a runner that goes away leaves nobody walking");
	Check(!GameWindow::KeyDown('W') && !GameWindow::KeyDown('F') && g_calls.back().kind == ActionEventKind::Released, "and no key held");
	{
		Runner again(path);
		Check(again.Ask("names").ends_with("act jump-exit-nearest walk skill-four keyboard-target-next"), "the next one can go on");
	}
	TestDriver::Unregister();
	Check(CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr) == INVALID_HANDLE_VALUE, "at the end the pipe is gone");

	const HANDLE taken = CreateNamedPipeW(path.c_str(), PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE, 1, 512, 512, 0, nullptr);
	g_log.clear();
	Check(!TestDriver::Register(&context) && Logged("[test] test mode does not start: "), "a pipe somebody else has made is not used: the plugin does not start, and says so");
	CloseHandle(taken);
}
}

namespace {
// serve <log> [plain | grab | bare | windowless | menus <save folder>]. "plain" is a mod that was not told of test mode. "grab" does all a game
// might to get to the front; "bare" does so with nothing to keep it behind. "windowless" never gets a window.
// "menus" begins at the title and has the way into a level and back (stand_in_menus.h); all others are in play.
//
// Whether it is active in its thread stands for being in front: on a desktop without the player Windows says that
// nobody is in front. A window that isn't activated can't be in front.
GameWindow::Front g_front = GameWindow::Front::Nobody;
GameWindow::Front WhoIsInFront() { return g_front; }

// The player's windows are on "Default".
bool OnADesktopOfItsOwn() {
	wchar_t name[64]{};
	DWORD size = 0;
	return GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof(name), &size) && std::wstring_view(name).starts_with(L"d2r-access-");
}
void Grab(HWND window, const char* when) {
	unsigned active = 0;
	const auto look = [&](unsigned bit) { if (GetActiveWindow() == window) active |= bit; };
	ShowWindow(window, SW_SHOW);
	look(1);
	SetWindowPos(window, HWND_TOP, 0, 0, 64, 48, SWP_SHOWWINDOW);
	look(2);
	BringWindowToTop(window);
	look(4);
	SetFocus(window);
	look(8);
	SetForegroundWindow(window);
	look(16);
	g_log.push_back(std::string("[stand-in] ") + when + ": active " + std::to_string(active));
}
// The window beside it is in front, and then closes: Windows looks for the next one.
void CloseAnother(HWND window) {
	const auto before = std::exchange(g_front, GameWindow::Front::Ours);
	const HWND another = CreateWindowExW(0, L"Static", L"", WS_POPUP | WS_VISIBLE, 0, 0, 64, 48, nullptr, nullptr, nullptr, nullptr);
	const bool there = GetActiveWindow() == another;
	DestroyWindow(another);
	g_log.push_back(std::string("[stand-in] another closed: ") + (there ? "" : "it was not active, ") + "active " + (GetActiveWindow() == window ? "1" : "0"));
	g_front = before;
}
StandInMenus g_menus(g_log, g_panels, g_focus, g_playing);
LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM first, LPARAM second) {
	if (message == WM_KEYDOWN) g_menus.Key(first);
	if (message == WM_DESTROY) PostQuitMessage(0);
	return DefWindowProcW(window, message, first, second);
}
void WriteLog(const char* path) {
	static size_t written = 0;
	FILE* file = nullptr;
	if (written == g_log.size()) return;
	file = _fsopen(path, written ? "ab" : "wb", _SH_DENYNO);
	if (!file) return;
	for (; written < g_log.size(); ++written) std::fprintf(file, "[2026-01-01 00:00:00.%03zu] [INFO] [Plugin:d2r-access] %s\r\n", written % 1000, g_log[written].c_str());
	std::fclose(file);
}
int Serve(const char* log, std::string_view how, const char* saves) {
	g_serving = true;
	const bool grabs = how == "grab" || how == "bare";
	if (grabs && !OnADesktopOfItsOwn()) return 3; // before it has a window
	if (how == "plain") SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Add("act", Key::F, Modifier::None);
	Add("grab", Key::G, Modifier::None);
	Add("close-another", Key::H, Modifier::None);
	auto loader = context;
	loader.exeBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
	if (how == "grab") StayBehind::Start(&loader, WhoIsInFront);
	WNDCLASSW kind{};
	kind.lpfnWndProc = Procedure;
	kind.lpszClassName = L"d2r-access-stand-in";
	RegisterClassW(&kind);
	const HWND window = how == "windowless" ? nullptr
		: CreateWindowExW(grabs ? 0 : WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, kind.lpszClassName, L"", WS_POPUP, grabs ? 0 : -32000, grabs ? 0 : -32000, 64, 48, nullptr, nullptr, nullptr, nullptr);
	if (grabs) Grab(window, "at the start");
	else ShowWindow(window, SW_SHOWNOACTIVATE);
	g_front = GameWindow::Front::Another; // from here on the player is somewhere
	const bool started = TestDriver::Register(&context);
	if (how == "bare") StayBehind::Stop();
	if (started) g_log.emplace_back("d2r-access loaded.");
	g_log.emplace_back("[speech] interrupts: Title Screen");
	if (how == "menus") g_menus.Open(saves);
	for (uint64_t called = 0, late = 0;;) {
		for (MSG message{}; PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE);) {
			if (message.message == WM_QUIT) { TestDriver::Unregister(); return 0; }
			DispatchMessageW(&message);
		}
		if (started) TestDriver::Tick(&context);
		for (; called < g_calls.size(); ++called) if (g_calls[called].kind == ActionEventKind::Pressed) {
			if (g_calls[called].id == "grab") Grab(window, "later");
			if (g_calls[called].id == "close-another") CloseAnother(window);
			g_log.push_back("[speech] interrupts: " + g_calls[called].id);
			late = GetTickCount64() + 300; // and more of it once the command is long answered, as a tooltip comes
		}
		if (late && GetTickCount64() >= late) {
			g_log.emplace_back("[speech] queued: something later");
			late = 0;
		}
		if (started) TestDriver::AfterUpdate(&context);
		WriteLog(log);
		Sleep(2);
	}
}
}

int main(int argc, char** argv) {
	if (argc >= 3 && std::string(argv[1]) == "serve") return Serve(argv[2], argc >= 4 ? argv[3] : "", argc == 5 ? argv[4] : "");
	if (argc == 2 && std::string(argv[1]) == "on") On();
	else Off();
	Passed();
	return 0;
}
