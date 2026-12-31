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
uint64_t g_now = 1000;
std::vector<std::string> Run(uint64_t update = 10) {
	g_events.clear();
	for (const uint64_t end = g_now + 2000; g_now < end; g_now += update) MenuMouse::Tick(g_now);
	return g_events;
}

// A row of the game's list as READ in 3.4.95041 (0x8CDA00): a press within 500 ms of the one before acts, and is not
// kept as one to pair with. `handled` is when the game gets to what an update sent it: at once or in its next one.
int ActsOn(uint64_t update, bool atOnce, uint64_t landedBefore) {
	std::vector<uint64_t> presses;
	const auto update1 = [&](uint64_t now) {
		const size_t before = g_events.size();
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
	Check(Run() == Events{"move 120,210", "wheel -3 120,210", "move 120,210"}, "and the wheel");
	Check(GameWindow::Refusals() == 0, "none of it needed real input");

	MenuMouse::ClickTwiceAt(button, MenuMouse::Button::Left);
	Check(Run() == Events{"move 120,210", "left down 120,210", "left up 120,210", "left down 120,210", "left up 120,210"}, "two clicks on a row");
	for (const uint64_t update : {10, 16, 100, 142, 266, 400, 900})
		for (const bool atOnce : {true, false})
			for (const uint64_t landed : {0, 200, 450, 700, 1500})
				Check(ActsOn(update, atOnce, landed) == 1, "a row is acted on once with " + std::to_string(update) + " ms between updates, handled "
					+ (atOnce ? "at once" : "later") + ", chosen " + std::to_string(landed) + " ms before");
	Check(GameWindow::Refusals() == 0, "without real input too");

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
