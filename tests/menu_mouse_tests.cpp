// The menu's clicks in test mode (menu_mouse.h, test_mode.h): each goes to the game's window by the game's own events,
// and none is a real one. Only in test mode: otherwise this test would click on the computer it runs on.
#include "game_window.h"
#include "menu_mouse.h"
#include "native_pointer.h"
#include "test_mode.h"
#include "test_support.h"

#include <windows.h>

#include <string>
#include <vector>

using namespace D2RAccess;

namespace {
std::vector<std::string> g_events;
HWND g_window = nullptr;
bool g_dispatches = true;
void Note(void* window, const std::string& event) { g_events.push_back(window == g_window ? event : "ELSEWHERE"); }
std::string At(NativeUi::Cell point) { return " " + std::to_string(point.x) + "," + std::to_string(point.y); }
}

namespace D2RAccess::NativePointer {
bool PlacePointer(NativeUi::Cell) noexcept { g_events.push_back("REAL POINTER"); return true; }
bool CanDispatchMouse() { return g_dispatches; }
void SetDirectMouseCanvas(NativeUi::Cell) noexcept {}
bool DispatchMouseMove(void* window, NativeUi::Cell point) noexcept { Note(window, "move" + At(point)); return true; }
bool DispatchMouseButton(void* window, bool right, bool down, NativeUi::Cell point) noexcept {
	Note(window, std::string(right ? "right " : "left ") + (down ? "down" : "up") + At(point));
	return true;
}
bool DispatchMouseWheel(void* window, int notches, NativeUi::Cell point) noexcept { Note(window, "wheel " + std::to_string(notches) + At(point)); return true; }
}

namespace {
std::vector<std::string> Run() {
	g_events.clear();
	for (uint64_t now = 1000; now < 3000; now += 10) MenuMouse::Tick(now);
	return g_events;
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
	MenuMouse::WheelAt(button, -3);
	Check(Run() == Events{"move 120,210", "wheel -3 120,210", "move 120,210"}, "and the wheel");
	Check(GameWindow::Refusals() == 0, "none of it needed real input");

	GameWindow::Feed(VK_RETURN, true);
	MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, VK_RETURN);
	Check(Run() == Events{"move 120,210", "left down 120,210"}, "a button is held for as long as the test's key");
	GameWindow::Feed(VK_RETURN, false);
	Check(Run() == Events{"left up 120,210"}, "and let go with it");

	for (const ClickModifiers::Keys with : {ClickModifiers::Keys{.shift = true}, ClickModifiers::Keys{.control = true}, ClickModifiers::Keys{.alt = true}}) {
		const unsigned before = GameWindow::Refusals();
		MenuMouse::ClickAt(button, MenuMouse::Button::Left, {}, 0, with);
		Check(Run().empty() && !MenuMouse::Busy() && GameWindow::Refusals() == before + 1, "a click with a modifier is left out, and never made without it");
	}

	g_dispatches = false;
	const unsigned before = GameWindow::Refusals();
	MenuMouse::ClickAt(button, MenuMouse::Button::Left);
	Check(Run().empty() && GameWindow::Refusals() == before, "where the game takes no events there is no click at all");
	DestroyWindow(g_window);
	Passed();
	return 0;
}
