// The menu's clicks in test mode (menu_mouse.h, test_mode.h): each goes to the game's window by the game's own events,
// and none is a real one. Only in test mode: otherwise this test would click on the computer it runs on.
#include "game_window.h"
#include "menu_mouse.h"
#include "native_pointer.h"
#include "test_mode.h"
#include "test_support.h"
#include "told_keys.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;

namespace {
std::vector<std::string> g_events;
HWND g_window = nullptr;
bool g_dispatches = true;
// How the game is with what it is sent: at once, as its own events are; an update or more later, as through Windows; or
// never counted, as with other code than the one we know.
enum class Game { AtOnce, Later, Uncounted };
Game g_game = Game::AtOnce;
unsigned g_presses = 0, g_releases = 0;
std::vector<std::pair<int, bool>> g_waiting; // updates until the game has it, and whether it is a press
int g_lag = 1;
bool g_overWidget = true; // the game knows a widget under the pointer
void Had(bool down) { ++(down ? g_presses : g_releases); }
void NextUpdate() {
	for (auto& [left, down] : g_waiting) if (--left == 0) Had(down);
	std::erase_if(g_waiting, [](const auto& event) { return event.first <= 0; });
}
void Note(void* window, const std::string& event) { g_events.push_back(window == g_window ? event : "ELSEWHERE"); }
std::string At(NativeUi::Cell point) { return " " + std::to_string(point.x) + "," + std::to_string(point.y); }
}

namespace { bool g_told = false; }
namespace D2RAccess::ToldKeys { bool Works() { return g_told; } }

namespace D2RAccess::NativePointer {
Hover Hovered() { return {true, g_overWidget ? uintptr_t{1} : 0}; }
unsigned Presses() { return g_presses; }
unsigned Releases() { return g_releases; }
bool PlacePointer(NativeUi::Cell) noexcept { g_events.push_back("REAL POINTER"); return true; }
bool CanDispatchMouse() { return g_dispatches; }
void SetDirectMouseCanvas(NativeUi::Cell) noexcept {}
bool DispatchMouseMove(void* window, NativeUi::Cell point) noexcept { Note(window, "move" + At(point)); return true; }
bool DispatchMouseButton(void* window, bool right, bool down, NativeUi::Cell point) noexcept {
	for (const auto& [key, name] : {std::pair{VK_SHIFT, "shift "}, std::pair{VK_CONTROL, "ctrl "}, std::pair{VK_MENU, "alt "}}) if (GameWindow::KeyDown(key)) g_events.push_back(name);
	Note(window, std::string(right ? "right " : "left ") + (down ? "down" : "up") + At(point));
	if (g_game == Game::AtOnce) Had(down);
	else if (g_game == Game::Later) g_waiting.push_back({g_lag, down});
	return true;
}
bool DispatchMouseWheel(void* window, int notches, NativeUi::Cell point) noexcept { Note(window, "wheel " + std::to_string(notches) + At(point)); return true; }
}

namespace {
uint64_t g_now = 1000;
std::vector<std::string> Run(uint64_t update = 10) {
	g_events.clear();
	for (const uint64_t end = g_now + 2000; g_now < end; g_now += update) { NextUpdate(); MenuMouse::Tick(g_now); }
	return g_events;
}

// One update; what it sent.
std::vector<std::string> Update(uint64_t ms = 17) {
	g_events.clear();
	g_now += ms;
	NextUpdate();
	MenuMouse::Tick(g_now);
	return g_events;
}

// A row of the game's list as READ in 3.4.95041 (0x8CDA00): a press within 500 ms of the one before acts, and is not
// kept as one to pair with. `handled` is when the game gets to what an update sent it: at once or in its next one.
int ActsOn(uint64_t update, bool atOnce, uint64_t landedBefore) {
	std::vector<uint64_t> presses;
	const auto update1 = [&](uint64_t now) {
		const size_t before = g_events.size();
		NextUpdate();
		MenuMouse::Tick(now);
		for (size_t i = before; i < g_events.size(); ++i) if (g_events[i].starts_with("left down")) presses.push_back(atOnce ? now : now + update);
	};
	const NativeUi::Rect row{100, 200, 40, 20};
	g_now += 5000; // whatever was clicked before is forgotten
	if (landedBefore) { // the click that chooses a row as the cursor comes to it
		MenuMouse::ClickAt(row, MenuMouse::Button::Left);
		for (const uint64_t end = g_now + landedBefore; g_now < end; g_now += update) update1(g_now);
	}
	MenuMouse::ClickTwiceAt(row, MenuMouse::Button::Left);
	for (const uint64_t end = g_now + 10000; g_now < end; g_now += update) update1(g_now);
	Check(!MenuMouse::Busy() && g_events.back().starts_with("left up"), "no button is left down");
	int acts = 0;
	uint64_t kept = 0;
	for (const uint64_t at : presses) if (kept && at - kept < 500) ++acts; else kept = at;
	return acts;
}
}

int main() {
	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();
	if (!TestMode::On()) return 1;
	const NativeUi::Rect button{100, 200, 40, 20}, back{300, 300, 10, 10};
	Check(!MenuMouse::Place(button) && g_events.empty(), "without a window nothing is placed");
	g_window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, -32000, -32000, 1280, 720, nullptr, nullptr, nullptr, nullptr);
	ShowWindow(g_window, SW_SHOWNOACTIVATE);
	using Events = std::vector<std::string>;

	Check(MenuMouse::Place(button) && MenuMouse::Direct() && g_events == Events{"move 120,210"}, "the game is told of the move");
	Check(!MenuMouse::At({120, 210}), "and where the real pointer is, is not asked");
	g_events.clear();
	MenuMouse::Nudge();
	Check(g_events == Events{"move 122,210", "move 120,210"}, "the nudge too");

	MenuMouse::ClickAt(button, MenuMouse::Button::Left, back);
	Check(Run() == Events{"move 120,210", "left down 120,210", "left up 120,210", "move 305,305"}, "a click is the game's own events, in the game's window");
	MenuMouse::ClickAt(button, MenuMouse::Button::Right);
	Check(Run() == Events{"move 120,210", "right down 120,210", "right up 120,210"}, "with either button");
	Check(NativePointer::EventButton(false) == 1 && NativePointer::EventButton(true) == 4, "by the game's own numbers: 2 is the middle one, which opened the automap");
	MenuMouse::WheelAt(button, -3);
	Check(Run() == Events{"move 120,210", "wheel -3 120,210"}, "and the wheel");
	Check(GameWindow::Refusals() == 0, "none of it needed real input");

	MenuMouse::ClickTwiceAt(button, MenuMouse::Button::Left);
	Check(Run() == Events{"move 120,210", "left down 120,210", "left up 120,210", "left down 120,210", "left up 120,210"}, "two clicks on a row");
	for (const uint64_t update : {10, 16, 100, 142, 266, 400, 900})
		for (const bool atOnce : {true, false})
			for (const uint64_t landed : {0, 200, 450, 700, 1500})
				Check(ActsOn(update, atOnce, landed) == 1, "a row is acted on once with " + std::to_string(update) + " ms between updates, handled "
					+ (atOnce ? "at once" : "later") + ", chosen " + std::to_string(landed) + " ms before");
	Check(GameWindow::Refusals() == 0, "without real input too");

	// How soon: what each update sends.
	const Events down{"move 120,210", "left down 120,210"}, up{"left up 120,210"}, none;
	for (const uint64_t ms : {7, 17, 33, 142, 900}) {
		const std::string at = ", " + std::to_string(ms) + " ms between updates";
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, back);
		Check(Update(ms) == down && MenuMouse::Busy(), "the button goes down in the first update" + at);
		Check(Update(ms) == Events{"left up 120,210", "move 305,305"} && !MenuMouse::Busy(), "and comes up in the next, and then it is over" + at);
		Check(Update(ms) == none, "once" + at);

		MenuMouse::ClickAt(button, MenuMouse::Button::Left);
		MenuMouse::ClickAt(back, MenuMouse::Button::Left);
		Check(Update(ms) == down && Update(ms) == Events{"left up 120,210", "move 305,305", "left down 305,305"}
			&& Update(ms) == Events{"left up 305,305"} && !MenuMouse::Busy(), "a second click follows the first, and neither is lost or doubled" + at);
	}
	for (const int lag : {1, 2, 5}) {
		g_game = Game::Later; g_lag = lag;
		const std::string at = ", when the game has it " + std::to_string(lag) + " updates later";
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, back);
		Check(Update() == down, "the press" + at);
		int updates = 1;
		while (Update() == none) ++updates;
		// The wait has an end: a press never counted is taken to be had after 3 updates and 50 ms.
		Check(g_events == up && updates == std::min(lag, 3), "no release before the game has had the press" + at);
		Check(MenuMouse::Busy(), "the click isn't over with it" + at);
		updates = 1;
		while (Update() == none) ++updates;
		Check(g_events == Events{"move 305,305"} && updates == std::min(lag, 3) && !MenuMouse::Busy(), "nor does the pointer leave before the game has had the release" + at);
		for (int i = 0; i < 10; ++i) (void)Update();
	}
	g_game = Game::Uncounted;
	for (const uint64_t ms : {7, 17, 142}) {
		MenuMouse::ClickAt(button, MenuMouse::Button::Left);
		Check(Update(ms) == down, "the press, uncounted");
		const uint64_t pressed = g_now;
		int updates = 1;
		while (Update(ms) == none) ++updates;
		Check(g_events == up && updates >= 3 && g_now - pressed >= 50, "where the game can't be asked the button is held for updates and time, with " + std::to_string(ms) + " ms between updates");
		for (int i = 0; i < 20; ++i) (void)Update(ms);
		Check(!MenuMouse::Busy(), "and the click ends");
	}
	g_game = Game::AtOnce;
	g_overWidget = false;
	MenuMouse::ClickAt(button, MenuMouse::Button::Left);
	Check(Update() == Events{"move 120,210"} && Update() == none, "nothing is pressed while the game knows nothing under the pointer");
	g_overWidget = true;
	Check(Update() == Events{"left down 120,210"} && Update() == up, "and it is as soon as it does");
	g_overWidget = false;
	MenuMouse::ClickAt(button, MenuMouse::Button::Left);
	Check(Run() == Events{"move 120,210", "left down 120,210", "left up 120,210"}, "a place that is no widget is clicked all the same");
	g_overWidget = true;

	GameWindow::Feed(VK_RETURN, true);
	MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, VK_RETURN);
	Check(Run() == Events{"move 120,210", "left down 120,210"}, "a button is held for as long as the test's key");
	GameWindow::Feed(VK_RETURN, false);
	Check(Run() == Events{"left up 120,210"}, "and let go with it");

	for (const ClickModifiers::Keys with : {ClickModifiers::Keys{.shift = true}, ClickModifiers::Keys{.control = true}, ClickModifiers::Keys{.alt = true}}) {
		const unsigned before = GameWindow::Refusals();
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, 0, with);
		Check(Run().empty() && !MenuMouse::Busy() && GameWindow::Refusals() == before + 1, "where the game can't be told of a modifier the click is left out, and never made without it");
	}
	g_told = true;
	struct Case { ClickModifiers::Keys with; int key; const char* name; };
	for (const auto& [with, key, name] : {Case{{.shift = true}, VK_SHIFT, "shift "}, Case{{.control = true}, VK_CONTROL, "ctrl "}, Case{{.alt = true}, VK_MENU, "alt "}}) {
		const unsigned before = GameWindow::Refusals();
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, 0, with);
		Check(Run() == Events{"move 120,210", name, "left down 120,210", name, "left up 120,210"} && GameWindow::Refusals() == before, "where it can, it has the key from before the press to the release");
		Check(!GameWindow::KeyDown(key) && (GetAsyncKeyState(key) & 0x8000) == 0, "and not after, and Windows never had it");
		// Broken off between press and release.
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, 0, with);
		while (Update(), std::ranges::find(g_events, "left down 120,210") == g_events.end()) {}
		Check(GameWindow::KeyDown(key), "down in the middle");
		MenuMouse::Reset();
		Check(!GameWindow::KeyDown(key) && !MenuMouse::Busy(), "a click that is given up leaves no key down");
	}
	// The test's own Shift, held before and after, is not ours to let go of.
	GameWindow::Feed(VK_SHIFT, true);
	MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, 0, {.shift = true});
	(void)Run();
	Check(GameWindow::KeyDown(VK_SHIFT), "a Shift the test holds stays down");
	GameWindow::LetGoOfKeys();

	g_dispatches = false;
	const unsigned before = GameWindow::Refusals();
	MenuMouse::ClickAt(button, MenuMouse::Button::Left);
	Check(Run().empty() && GameWindow::Refusals() == before, "where the game takes no events there is no click at all");
	DestroyWindow(g_window);
	Passed();
	return 0;
}
