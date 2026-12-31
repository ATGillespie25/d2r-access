#include "menu_mouse.h"

#include "game_window.h"
#include "native_pointer.h"
#include "test_mode.h"
#include "ui_canvas.h"

#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <optional>
#include <utility>

namespace D2RAccess::MenuMouse {
namespace {
// Policy, not game constants. The game reads the mouse once a frame.
constexpr uint64_t SettleMs = 60; // from a move of the pointer to a press on what it is on
constexpr uint64_t HoldMs = 40;   // from a press to its release
// READ in 3.4.95041 (0x8CDA00): a press on a list's row this soon after the one before acts on the row.
constexpr uint64_t RowPairMs = 500;
constexpr int CornerSide = 8;     // the corner the pointer rests in during play, its middle 4 pixels from the edges
constexpr int PointerSlack = 2;   // pixels a pointer may stand off a point and still be on it
constexpr int ProbeStep = 4;      // UI units beside a point: more than a pixel in any layout

enum class Act { Place, Down, Up, Wheel };
struct Step {
	Act act = Act::Place;
	Button button = Button::Left;
	NativeUi::Rect rect;
	uint64_t wait = 0; // after the step before it
	int key = 0;       // a release waits for this key to be let go
	int notches = 0;
	ClickModifiers::Keys with; // held for the game from the click's first step to its release
	bool alone = false;    // not before the last click is too old to be one of a pair with it
	bool together = false; // in the same update as the step before it
};
std::deque<Step> g_steps;
ClickModifiers::Loan g_loan;
uint64_t g_last = 0;   // when the last step was done
uint64_t g_pressed = 0; // when a button last went down or up; 0 for never
bool g_down[2]{};          // a press of ours still waits for its release
bool g_direct = false;     // the last Place used D2R's native window mouse event queue
NativeUi::Cell g_directPoint{};
HWND g_directWindow = nullptr;

bool Foreground() { return GameWindow::InFront(); }

bool InClient(NativeUi::Cell point) {
	const HWND window = GameWindow::Window();
	RECT client{};
	if (!Foreground() || !GetClientRect(window, &client)) return false;
	return point.x >= client.left && point.y >= client.top && point.x < client.right && point.y < client.bottom;
}

void SendKeys(const ClickModifiers::Keys& keys, bool down) {
	INPUT inputs[3]{};
	UINT count = 0;
	for (const auto& [wanted, key] : {std::pair{keys.shift, VK_SHIFT}, std::pair{keys.control, VK_CONTROL}, std::pair{keys.alt, VK_MENU}}) {
		if (!wanted) continue;
		auto& input = inputs[count++];
		input.type = INPUT_KEYBOARD;
		input.ki.wVk = static_cast<WORD>(key);
		input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC));
		input.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
	}
	if (count) (void)GameWindow::Send(count, inputs, sizeof(INPUT), "Shift, Ctrl or Alt for a click");
}

// False when the click can't have them. In test mode the game would see it without, and that is another click: it moves
// an item where it should have sold it.
bool Hold(const ClickModifiers::Keys& with) {
	if (!with.Any()) return true;
	if (TestMode::On()) {
		GameWindow::Refuse("a click with Shift, Ctrl or Alt");
		return false;
	}
	const auto down = &GameWindow::KeyDown;
	SendKeys(g_loan.Press(with, {.shift = down(VK_SHIFT), .control = down(VK_CONTROL), .alt = down(VK_MENU)}), true);
	return true;
}

void Send(Button button, bool down) {
	if (g_direct) {
		HWND window = Foreground() ? GameWindow::Window() : nullptr;
		if ((!window || !IsWindow(window)) && !down && g_directWindow && IsWindow(g_directWindow))
			window = g_directWindow;
		if (!window || !IsWindow(window)) {
			if (!down) g_down[static_cast<size_t>(button)] = false;
			return;
		}
		if (NativePointer::DispatchMouseButton(window, button == Button::Right, down, g_directPoint))
			g_down[static_cast<size_t>(button)] = down;
		else if (!down)
			g_down[static_cast<size_t>(button)] = false;
		return;
	}
	INPUT input{};
	input.type = INPUT_MOUSE;
	input.mi.dwFlags = button == Button::Left ? (down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP)
		: (down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP);
	(void)GameWindow::Send(1, &input, sizeof(input), "a click");
	g_down[static_cast<size_t>(button)] = down;
}

void Wheel(int notches) {
	if (g_direct) {
		if (Foreground() && g_directWindow && IsWindow(g_directWindow))
			(void)NativePointer::DispatchMouseWheel(g_directWindow, notches, g_directPoint);
		return;
	}
	INPUT input{};
	input.type = INPUT_MOUSE;
	input.mi.dwFlags = MOUSEEVENTF_WHEEL;
	input.mi.mouseData = static_cast<DWORD>(notches * WHEEL_DELTA);
	(void)GameWindow::Send(1, &input, sizeof(input), "the wheel");
}

void Press(Button button, uint64_t settle, int heldBy, ClickModifiers::Keys with) {
	g_steps.push_back({.act = Act::Down, .button = button, .wait = settle, .with = with});
	g_steps.push_back({.act = Act::Up, .button = button, .wait = HoldMs, .key = heldBy, .with = with});
}
}

namespace {
// The point of the rectangle nearest its middle that a screen shows, in client pixels.
std::optional<NativeUi::Cell> Shown(const NativeUi::Rect& rect) {
	const NativeUi::Cell middle{rect.x + rect.width / 2, rect.y + rect.height / 2};
	const HWND window = GameWindow::Window();
	POINT origin{0, 0}, screen{middle.x, middle.y};
	if (!ClientToScreen(window, &origin) || !ClientToScreen(window, &screen)) return std::nullopt;
	MONITORINFO monitor{};
	monitor.cbSize = sizeof(monitor);
	if (!GetMonitorInfoW(MonitorFromPoint(screen, MONITOR_DEFAULTTONEAREST), &monitor)) return std::nullopt;
	const auto& shown = monitor.rcMonitor;
	const NativeUi::Cell point{std::clamp<int>(screen.x, shown.left, shown.right - 1) - origin.x,
		std::clamp<int>(screen.y, shown.top, shown.bottom - 1) - origin.y};
	if (point.x < rect.x || point.y < rect.y || point.x >= rect.x + rect.width || point.y >= rect.y + rect.height) return std::nullopt;
	return point;
}
}

NativeUi::Cell ClientSize() {
	RECT client{};
	if (!Foreground() || !GetClientRect(GameWindow::Window(), &client)) return {};
	return {client.right - client.left, client.bottom - client.top};
}

bool Direct() { return g_direct; }

bool Within(NativeUi::Cell point) {
	const auto client = ClientSize();
	const auto bounds = UiCanvas::Bounds({client.x, client.y}, NativePointer::CanDispatchMouse());
	return UiCanvas::Contains(bounds, point.x, point.y);
}

NativeUi::Rect BottomCorner() {
	RECT client{};
	if (!Foreground() || !GetClientRect(GameWindow::Window(), &client)) return {};
	return {client.left, client.bottom - CornerSide, CornerSide, CornerSide};
}

bool At(NativeUi::Cell point) {
	POINT pointer{}, wanted{point.x, point.y};
	if (!GameWindow::Pointer(pointer) || !ClientToScreen(GameWindow::Window(), &wanted)) return false;
	return std::abs(pointer.x - wanted.x) <= PointerSlack && std::abs(pointer.y - wanted.y) <= PointerSlack;
}

bool Answers(NativeUi::Cell point) {
	POINT beside{}, back{};
	if (!NativePointer::PlacePointer({point.x + ProbeStep, point.y}) || !GameWindow::Pointer(beside)) return false;
	if (!NativePointer::PlacePointer(point) || !GameWindow::Pointer(back)) return false;
	return beside.x != back.x || beside.y != back.y;
}

void Nudge() {
	if (g_direct) {
		if (!Foreground() || !g_directWindow || !IsWindow(g_directWindow)) return;
		(void)NativePointer::DispatchMouseMove(g_directWindow, {g_directPoint.x + 2, g_directPoint.y});
		(void)NativePointer::DispatchMouseMove(g_directWindow, g_directPoint);
		return;
	}
	POINT at{};
	if (!GameWindow::Pointer(at)) return;
	const int left = GetSystemMetrics(SM_XVIRTUALSCREEN), top = GetSystemMetrics(SM_YVIRTUALSCREEN);
	const int width = GetSystemMetrics(SM_CXVIRTUALSCREEN), height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
	if (width <= 1 || height <= 1) return;
	// Absolute places: a move of one count relative can come to no pixel at all
	// once the pointer's acceleration has had its say.
	const POINT points[2] = {{at.x + 2, at.y}, at};
	INPUT inputs[2]{};
	for (int i = 0; i < 2; ++i) {
		inputs[i].type = INPUT_MOUSE;
		inputs[i].mi.dx = static_cast<LONG>((static_cast<long long>(points[i].x - left) * 65535) / (width - 1));
		inputs[i].mi.dy = static_cast<LONG>((static_cast<long long>(points[i].y - top) * 65535) / (height - 1));
		inputs[i].mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
	}
	(void)GameWindow::Send(2, inputs, sizeof(INPUT), "a nudge of the pointer");
}

bool Place(const NativeUi::Rect& rect) {
	if (rect.width <= 0 || rect.height <= 0) return false;
	const HWND window = GameWindow::Window();
	// In test mode the real pointer is somebody else's, so the game is told of every move and click by its own events.
	if (const auto point = TestMode::On() ? std::nullopt : Shown(rect); point && InClient(*point)) {
		g_direct = false;
		g_directWindow = nullptr;
		NativePointer::SetDirectMouseCanvas({});
		return NativePointer::PlacePointer(*point);
	}
	if (!Foreground() || !NativePointer::CanDispatchMouse()) return false;
	const auto client = ClientSize();
	const auto bounds = UiCanvas::Bounds({client.x, client.y}, true);
	const NativeUi::Cell middle{rect.x + rect.width / 2, rect.y + rect.height / 2};
	if (!UiCanvas::Contains(bounds, middle.x, middle.y)) return false;
	NativePointer::SetDirectMouseCanvas({bounds.width, bounds.height});
	if (!NativePointer::DispatchMouseMove(window, middle)) {
		NativePointer::SetDirectMouseCanvas({});
		return false;
	}
	g_direct = true;
	g_directPoint = middle;
	g_directWindow = window;
	return true;
}

void Click(Button button, int heldBy, ClickModifiers::Keys with) { Press(button, g_steps.empty() ? 0 : SettleMs, heldBy, with); }

void ClickAt(const NativeUi::Rect& rect, Button button, const NativeUi::Rect& after, int heldBy, ClickModifiers::Keys with) {
	g_steps.push_back({.act = Act::Place, .button = button, .rect = rect, .wait = g_steps.empty() ? 0 : SettleMs, .with = with});
	Press(button, SettleMs, heldBy, with);
	if (after.width > 0 && after.height > 0) g_steps.push_back({Act::Place, button, after, SettleMs});
}

void ClickTwiceAt(const NativeUi::Rect& rect, Button button) {
	if (!TestMode::On()) {
		ClickAt(rect, button);
		ClickAt(rect, button);
		return;
	}
	g_steps.push_back({.act = Act::Place, .button = button, .rect = rect, .wait = g_steps.empty() ? 0 : SettleMs});
	g_steps.push_back({.act = Act::Down, .button = button, .wait = SettleMs, .alone = true});
	g_steps.push_back({.act = Act::Up, .button = button, .together = true});
	g_steps.push_back({.act = Act::Down, .button = button, .together = true});
	g_steps.push_back({.act = Act::Up, .button = button, .wait = HoldMs});
}

void WheelAt(const NativeUi::Rect& rect, int notches) {
	g_steps.push_back({Act::Place, Button::Left, rect, g_steps.empty() ? 0 : SettleMs});
	g_steps.push_back({Act::Wheel, Button::Left, {}, SettleMs, 0, notches});
	// Kept busy until the game has drawn the list where the wheel left it.
	g_steps.push_back({Act::Place, Button::Left, rect, SettleMs});
}

void PlaceAfter(const NativeUi::Rect& rect) {
	g_steps.push_back({Act::Place, Button::Left, rect, g_steps.empty() ? 0 : SettleMs});
}

bool Busy() { return !g_steps.empty(); }

namespace {
// Whether the step was done, so that one that belongs with it may follow.
bool DoStep(uint64_t now) {
	if (g_steps.empty()) return false;
	if (!Foreground()) {
		// Another window has the mouse now: nothing more is clicked, and a
		// button of ours is not left held.
		Reset();
		return false;
	}
	const Step step = g_steps.front();
	if (!Hold(step.with)) { Reset(); return false; }
	if (now - g_last < step.wait) return false;
	if (step.alone && g_pressed && now - g_pressed < RowPairMs) return false;
	if (step.act == Act::Up && step.key && GameWindow::KeyDown(step.key)) return false;
	g_steps.pop_front();
	g_last = now;
	switch (step.act) {
	case Act::Place:
		// Never a click on whatever the pointer happens to be over.
		if (!Place(step.rect)) Reset();
		break;
	case Act::Down:
		Send(step.button, true);
		g_pressed = now;
		break;
	case Act::Up:
		Send(step.button, false);
		SendKeys(g_loan.GiveBack(), false);
		g_pressed = now;
		break;
	case Act::Wheel: Wheel(step.notches); break;
	}
	return true;
}
}

void Tick(uint64_t now) {
	while (DoStep(now) && !g_steps.empty() && g_steps.front().together) {}
}

void Reset() {
	g_steps.clear();
	for (const auto button : {Button::Left, Button::Right})
		if (g_down[static_cast<size_t>(button)]) Send(button, false);
	SendKeys(g_loan.GiveBack(), false);
	g_direct = false;
	g_directWindow = nullptr;
	NativePointer::SetDirectMouseCanvas({});
}
}
