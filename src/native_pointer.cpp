#include "native_pointer.h"
#include "game_window.h"
#include "native_memory.h"
#include "native_cursor_gesture.h"
#include "layout_check.h"
#include "native_widgets.h"
#include "async_log.h"
#include "test_mode.h"
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>

namespace D2RAccess::NativePointer {
namespace {
// D2R 3.3.93787. Native cursor update/reset, cursor positioning, and the
// FocusableWidget selection contract are derived in docs/progression.md.
constexpr uintptr_t CursorUpdateRva = 0x234820, CursorResetRva = 0x2347B0;
constexpr uintptr_t CursorPositionRva = 0x14F690, SelectRva = 0x876CA0;
constexpr uintptr_t RefreshHoverRva = 0x8676E0; // stock cursor commit 0x2346C0 calls this after positioning
// Native window mouse event queue (0x120A2F0, identical in 1.3.0-beta and 1.3.1-beta 3.4.95041 dumps).
constexpr uintptr_t WindowEventRva = 0x120A2F0;
constexpr uint32_t MouseDownEvent = 0x0A, MouseMoveEvent = 0x0B, MouseWheelEvent = 0x0C, MouseUpEvent = 0x0E;
// UpdateMousePos (0x14FAE0, identical in 1.3.0-beta and 1.3.1-beta 3.4.95041 dumps) clamps
// [0x2A886F0]/[0x2A886F4] to the client rect even after 0x7F350 leaves canvas coordinates intact.
constexpr uintptr_t MousePosUpdateRva = 0x14FAE0;
constexpr uint8_t MousePosUpdatePrefix[] = {
	0x48, 0x83, 0xEC, 0x28, 0x8B, 0x05, 0x06, 0x8C, 0x93, 0x02,
	0x44, 0x8B, 0x05, 0x03, 0x8C, 0x93, 0x02
};
constexpr size_t MouseLoadXDisp = 0x06, MouseLoadXEnd = 0x0A;
constexpr size_t MouseLoadYDisp = 0x0D, MouseLoadYEnd = 0x11;
constexpr size_t MouseStoreXDisp = 0x13, MouseStoreXEnd = 0x17;
constexpr size_t MouseStoreYDisp = 0x19, MouseStoreYEnd = 0x1D;
constexpr size_t FocusManagerOffset = 0xD0; // 0x846020
constexpr size_t FocusRectSlot = 0x80, SelectSlot = 0xA0, OwnerPanelOffset = 0x550;
constexpr uint8_t UpdatePrefix[] = {0x40, 0x53, 0x57, 0x48, 0x83, 0xEC, 0x48, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9};
// The window's handlers of a button going down and up. Each begins by taking the pointer's place with 0x14FAE0, and by
// where that call returns to one event is told from another. docs/engine-facts.md#the-mouse-in-the-games-window
constexpr uintptr_t LeftDownReturn = 0x83F45B, LeftUpReturn = 0x83F8BB, RightDownReturn = 0x83FD04, RightUpReturn = 0x84016B;
constexpr size_t HoveredWidgetOffset = 0x178; // FocusManager's widget under the pointer (RefreshHover, 0x868350)
struct Rect { int x, y, width, height; };
struct Point { int x, y; };
uintptr_t g_base = 0;
uintptr_t g_activeInput = 0;
uintptr_t g_windowEvent = 0;
uintptr_t g_mouseX = 0, g_mouseY = 0;
void* g_origMousePos = nullptr;
std::atomic<unsigned> g_presses{0}, g_releases{0};
uintptr_t g_handlers = 0; // the game's base when its handlers are the ones we know
std::atomic<int> g_directCanvasW{0}, g_directCanvasH{0};
// Begin-edit, what the game's own A on a focused text box calls (0x88BDC5): it makes the
// box the active editor and opens the game's text entry panel. docs/multiplayer.md
constexpr uintptr_t BeginEditRva = 0x88C810, IsEditingRva = 0x88B180;
// InputTextBoxWidget's edit callback reads the active editor through a RIP-relative load.
// Evidence: docs/multiplayer.md.
constexpr uintptr_t EditCallbackRva = 0x88C7C0;
constexpr size_t EditLoadEnd = 18, EditDisplacement = 14;
constexpr size_t BeginEditStoreDisplacement = 0x31, BeginEditStoreEnd = 0x35;
constexpr size_t FocusedWidgetOffset = 0x190; // FocusManager's focused widget (HasFocus 0x876160)
constexpr size_t InputEnabledOffset = 0x589;  // a text box's input switch, 1 from its constructor (0x886E20)
uintptr_t g_beginEdit = 0;
void* g_original = nullptr;
std::atomic<bool> g_hold{false};

struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{CursorUpdateRva, 758, 0x42B29489B17C3CC5ULL},
	{CursorResetRva, 110, 0xCD19FEB69D483348ULL},
	{CursorPositionRva, 142, 0xE9FC8C409188BA5BULL},
	{RefreshHoverRva, 2050, 0x820AFAD8A9E746A3ULL},
	{SelectRva, 209, 0x7FDFB7DE02DC24A4ULL},
};
constexpr Evidence MouseChecks[] = {
	{WindowEventRva, 392, 0xD442B755C17AA88EULL},
	{MousePosUpdateRva, 161, 0xA526A48381A56E15ULL},
};
constexpr Evidence ClickChecks[] = {
	{0x83F400, 1121, 0x12BCC62E820516D1ULL}, // left down
	{0x83F870, 1098, 0xD256160408BF962BULL}, // left up
	{0x83FCC0, 1113, 0xA211238207F3B65AULL}, // right down
	{0x840120, 1082, 0xECF24EDB67B080D3ULL}, // right up
};
constexpr Evidence EditorChecks[] = {{EditCallbackRva, 70, 0xDCE157A48E967182ULL}};
constexpr Evidence BeginEditChecks[] = {
	{BeginEditRva, 997, 0xE8A892D6A57B9456ULL},
	{IsEditingRva, 93, 0x7298296C487290B9ULL},
};

// The game's focus manager, 0 while where it lies is not known.
uintptr_t FocusManager() noexcept {
	uintptr_t manager = 0;
	const auto panels = NativeWidgets::Verified(NativeWidgets::Part::Focus) ? NativeWidgets::PanelManager() : 0;
	return panels && NativeMemory::Peek(panels + FocusManagerOffset, manager) ? manager : 0;
}

void UpdateCursor(uintptr_t cursor, uint64_t now) {
	if (NativeCursorGesture::Intercept(cursor, g_hold.load(),
		reinterpret_cast<NativeCursorGesture::ResetFn>(g_base + CursorResetRva))) return;
	if (g_original) reinterpret_cast<void(*)(uintptr_t, uint64_t)>(g_original)(cursor, now);
}
bool ReadRectAt(uintptr_t widget, uint64_t selection, Rect& rect) noexcept {
	uintptr_t vtable = 0, function = 0;
	if (!NativeMemory::Peek(widget, vtable) || !NativeMemory::Peek(vtable + FocusRectSlot, function)
		|| !NativeMemory::Executable(function)) return false;
	__try {
		reinterpret_cast<Rect*(*)(uintptr_t, Rect*, uint64_t)>(function)(widget, &rect, selection);
		return rect.width > 0 && rect.height > 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ReadRect(uintptr_t widget, Rect& rect) noexcept {
	uintptr_t vtable = 0, function = 0;
	if (!NativeMemory::Peek(widget, vtable) || !NativeMemory::Peek(vtable + FocusRectSlot, function)
		|| !NativeMemory::Executable(function)) return false;
	__try {
		reinterpret_cast<Rect*(*)(uintptr_t, Rect*, uint64_t)>(function)(widget, &rect, NativeUi::FocusSelection(widget));
		return rect.width > 0 && rect.height > 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SendWindowEvent(void* window, uint32_t type, int64_t param, NativeUi::Cell point) noexcept {
	if (!g_windowEvent || !window) return false;
	__try {
		reinterpret_cast<void(*)(HWND, uint32_t, int64_t, int64_t, int64_t, uint64_t)>(g_windowEvent)(
			static_cast<HWND>(window), type, param, static_cast<int64_t>(point.x), static_cast<int64_t>(point.y), 0);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// Out of controller mode 0x14F690 clamps nothing (READ, 3.3.93787). It keeps the point as the game's mouse position,
// turns it into window pixels (0x7F210) and moves the real pointer there (0x120A280: ClientToScreen, SetCursorPos),
// without asking whether the game is in front. So this is the only call of it: the pointer of a player who is in
// another window is not touched.
bool MovePointer(Point point) {
	if (!GameWindow::MayMovePointer()) return false;
	reinterpret_cast<void(*)(Point)>(g_base + CursorPositionRva)(point);
	return true;
}
bool SelectNative(uintptr_t widget, const Rect& rect, uint64_t selection) noexcept {
	const uintptr_t manager = FocusManager();
	if (!manager) return false;
	__try {
		const Point center{rect.x + rect.width / 2, rect.y + rect.height / 2};
		if (MovePointer(center))
			// Match the stock cursor commit: recompute hover and its notifications,
			// so tooltips/actions follow this target even while cursor travel is held.
			reinterpret_cast<void(*)(uintptr_t, bool)>(g_base + RefreshHoverRva)(manager, false);
		else if (!TestMode::On()) return false;
		else (void)SendWindowEvent(GameWindow::Window(), MouseMoveEvent, 0, {center.x, center.y});
		return reinterpret_cast<bool(*)(uintptr_t, uint64_t)>(g_base + SelectRva)(widget, selection);
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void UpdateMousePos(int x, int y) {
	switch (g_handlers ? reinterpret_cast<uintptr_t>(_ReturnAddress()) - g_handlers : 0) {
	case LeftDownReturn: case RightDownReturn: ++g_presses; break;
	case LeftUpReturn: case RightUpReturn: ++g_releases; break;
	}
	if (g_origMousePos) reinterpret_cast<void(*)(int, int)>(g_origMousePos)(x, y);
	const int w = g_directCanvasW.load(std::memory_order_relaxed);
	const int h = g_directCanvasH.load(std::memory_order_relaxed);
	if (w > 0 && h > 0 && g_mouseX && g_mouseY) {
		*reinterpret_cast<int32_t*>(g_mouseX) = std::clamp(x, 0, w - 1);
		*reinterpret_cast<int32_t*>(g_mouseY) = std::clamp(y, 0, h - 1);
	}
}
}
bool Initialize(const D2RL::PluginContext* context) {
	g_base = 0;
	g_activeInput = 0;
	g_windowEvent = 0;
	g_mouseX = 0;
	g_mouseY = 0;
	g_origMousePos = nullptr;
	g_handlers = 0;
	g_directCanvasW = 0;
	g_directCanvasH = 0;
	g_hold = false;
	NativeCursorGesture::ResetTracking();
	if (!context || !NativeWidgets::SupportsTree()) return false;
	const auto base = context->exeBase;
	int32_t loadXDisp = 0, loadYDisp = 0, storeXDisp = 0, storeYDisp = 0;
	const bool mouseCodeOk = LayoutCheck::Verify(context, base, MouseChecks, "menu-mouse", "controls outside the window stay out of reach")
		&& NativeMemory::Peek(base + MousePosUpdateRva + MouseLoadXDisp, loadXDisp)
		&& NativeMemory::Peek(base + MousePosUpdateRva + MouseLoadYDisp, loadYDisp)
		&& NativeMemory::Peek(base + MousePosUpdateRva + MouseStoreXDisp, storeXDisp)
		&& NativeMemory::Peek(base + MousePosUpdateRva + MouseStoreYDisp, storeYDisp);
	uintptr_t mouseX = 0, mouseY = 0;
	bool mouseHookOk = false;
	if (mouseCodeOk) {
		mouseX = base + MousePosUpdateRva + MouseLoadXEnd + loadXDisp;
		mouseY = base + MousePosUpdateRva + MouseLoadYEnd + loadYDisp;
		const uintptr_t storeX = base + MousePosUpdateRva + MouseStoreXEnd + storeXDisp;
		const uintptr_t storeY = base + MousePosUpdateRva + MouseStoreYEnd + storeYDisp;
		if (storeX == mouseX && storeY == mouseY && mouseY == mouseX + sizeof(int32_t)) {
			mouseHookOk = context->InstallInlineHook(MousePosUpdateRva, MousePosUpdatePrefix, sizeof(MousePosUpdatePrefix),
				reinterpret_cast<void*>(&UpdateMousePos), &g_origMousePos) && g_origMousePos != nullptr;
		}
	}
	if (mouseHookOk) {
		g_windowEvent = base + WindowEventRva;
		g_mouseX = mouseX;
		g_mouseY = mouseY;
		if (LayoutCheck::Verify(context, base, ClickChecks, "menu-clicks", "each click of a menu waits longer than it needs to")) g_handlers = base;
		AsyncLog::Info(context, "[menu-mouse] Verified native window mouse event dispatch and canvas unclamping.");
	} else {
		g_windowEvent = 0;
		g_mouseX = 0;
		g_mouseY = 0;
		g_origMousePos = nullptr;
		FeatureReport::Note("menu-mouse");
		AsyncLog::Warn(context, "[menu-mouse] Native window mouse dispatch/unclamping unavailable; off-window controls stay out of reach.");
	}
	if (!LayoutCheck::Verify(context, base, Checks, "skill-grid", "the keyboard's menus and the pad's skill tree are off")) return false;
	g_base = base;
	int32_t displacement = 0;
	if (LayoutCheck::Verify(context, base, EditorChecks, "typing", "whether the game takes typed text is not known")
		&& NativeMemory::Peek(base + EditCallbackRva + EditDisplacement, displacement))
		g_activeInput = base + EditCallbackRva + EditLoadEnd + displacement;
	// Begin-edit stores the box into the same global: it must be the one read above.
	g_beginEdit = 0;
	if (g_activeInput && LayoutCheck::Verify(context, base, BeginEditChecks, "begin-edit", "a text box the game does not open for typing stays shut")
		&& NativeMemory::Peek(base + BeginEditRva + BeginEditStoreDisplacement, displacement)
		&& base + BeginEditRva + BeginEditStoreEnd + displacement == g_activeInput)
		g_beginEdit = base + BeginEditRva;
	AsyncLog::InfoF(context, "[typing] Begin-edit %s.", g_beginEdit ? "verified" : "unavailable");
	if (!context->InstallInlineHook(CursorUpdateRva, UpdatePrefix, sizeof(UpdatePrefix), reinterpret_cast<void*>(&UpdateCursor), &g_original)) {
		g_base = 0;
		FeatureReport::Note("skill-grid");
		AsyncLog::Warn(context, "[skill-grid] Cursor hook unavailable; the keyboard's menus and the pad's skill tree are off.");
		return false;
	}
	AsyncLog::Info(context, "[skill-grid] Verified cursor adapter installed.");
	return true;
}
bool Available() { return g_base != 0 && g_original != nullptr; }
unsigned Presses() { return g_presses.load(); }
unsigned Releases() { return g_releases.load(); }
Hover Hovered() {
	Hover hover;
	const uintptr_t manager = Available() ? FocusManager() : 0;
	if (!manager || !NativeMemory::Peek(manager + HoveredWidgetOffset, hover.widget)) return {};
	hover.known = true;
	return hover;
}
void HoldCursor(bool hold) { g_hold = hold && Available(); }
NativeUi::Cell Position(uintptr_t widget) {
	Rect rect{};
	if (!Available() || !NativeUi::Visible(widget) || !ReadRect(widget, rect)) return {};
	return {rect.x + rect.width / 2, rect.y + rect.height / 2};
}
std::optional<NativeUi::Rect> FocusRect(uintptr_t widget) {
	uintptr_t vtable = 0, select = 0;
	Rect rect{};
	if (!Available() || !NativeUi::Visible(widget)
		|| !NativeMemory::Peek(widget, vtable) || !NativeMemory::Peek(vtable + SelectSlot, select)
		|| select != g_base + SelectRva || !ReadRect(widget, rect)) return std::nullopt;
	return NativeUi::Rect{rect.x, rect.y, rect.width, rect.height};
}
std::optional<NativeUi::Rect> RectAt(uintptr_t widget, uint64_t selection) {
	uintptr_t vtable = 0, select = 0;
	Rect rect{};
	if (!Available() || !NativeUi::Visible(widget)
		|| !NativeMemory::Peek(widget, vtable) || !NativeMemory::Peek(vtable + SelectSlot, select)
		|| select != g_base + SelectRva || !ReadRectAt(widget, selection, rect)) return std::nullopt;
	return NativeUi::Rect{rect.x, rect.y, rect.width, rect.height};
}
uintptr_t Owner(uintptr_t widget) {
	uintptr_t owner = 0;
	if (!widget || !NativeMemory::Peek(widget + OwnerPanelOffset, owner) || !NativeUi::Visible(owner)) return 0;
	return owner;
}
bool PlacePointer(NativeUi::Cell point) noexcept {
	if (!Available()) return false;
	// Hover is recomputed from it, as the stock cursor commit 0x2346C0 does:
	// without that the game went on showing the tooltip of what the mouse was
	// last over (MEASURED 2026-09-28 09:08: "Kashya" on the list of skills, and
	// no skill's own tooltip, name only, the nudge sent every time).
	const uintptr_t manager = FocusManager();
	__try {
		if (!MovePointer({point.x, point.y})) return false;
		if (manager) reinterpret_cast<void(*)(uintptr_t, bool)>(g_base + RefreshHoverRva)(manager, false);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool CanDispatchMouse() {
	return g_windowEvent != 0 && g_origMousePos != nullptr && g_mouseX != 0 && g_mouseY != 0;
}
void SetDirectMouseCanvas(NativeUi::Cell bounds) noexcept {
	const bool valid = bounds.x > 0 && bounds.y > 0;
	g_directCanvasW.store(valid ? bounds.x : 0, std::memory_order_relaxed);
	g_directCanvasH.store(valid ? bounds.y : 0, std::memory_order_relaxed);
}
bool DispatchMouseMove(void* window, NativeUi::Cell point) noexcept {
	return SendWindowEvent(window, MouseMoveEvent, 0, point);
}
bool DispatchMouseButton(void* window, bool right, bool down, NativeUi::Cell point) noexcept {
	return SendWindowEvent(window, down ? MouseDownEvent : MouseUpEvent, EventButton(right), point);
}
bool DispatchMouseWheel(void* window, int notches, NativeUi::Cell point) noexcept {
	return SendWindowEvent(window, MouseWheelEvent, static_cast<int64_t>(notches) * WHEEL_DELTA, point);
}
std::optional<bool> TextEditing() {
	uintptr_t editor = 0;
	if (!Available() || !g_activeInput || !NativeMemory::Peek(g_activeInput, editor)) return std::nullopt;
	return editor != 0;
}
uintptr_t ActiveTextInput(uintptr_t panel) {
	uintptr_t editor = 0, owner = 0;
	if (!Available() || !g_activeInput || !panel || !NativeMemory::Peek(g_activeInput, editor) || !editor
		|| !NativeMemory::Peek(editor + OwnerPanelOffset, owner) || owner != panel || !NativeUi::Visible(editor)) return 0;
	return editor;
}
uintptr_t AnyActiveTextInput(uintptr_t& owner) {
	uintptr_t editor = 0;
	owner = 0;
	if (!Available() || !g_activeInput || !NativeMemory::Peek(g_activeInput, editor) || !editor
		|| !NativeMemory::Peek(editor + OwnerPanelOffset, owner) || !owner || !NativeUi::Visible(editor)) return 0;
	return editor;
}
namespace {
bool CallBeginEdit(uintptr_t box) noexcept {
	__try {
		reinterpret_cast<void(*)(uintptr_t)>(g_beginEdit)(box);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
const char* BeginEdit(uintptr_t box) {
	if (!Available() || !g_beginEdit) return "begin-edit unavailable";
	uintptr_t editor = 0, focused = 0;
	uint8_t enabled = 0;
	const uintptr_t manager = FocusManager();
	if (!box || !NativeMemory::Peek(g_activeInput, editor)) return "unreadable";
	if (editor) return "another box is edited";
	if (!manager || !NativeMemory::Peek(manager + FocusedWidgetOffset, focused) || focused != box) return "the box does not have the game's focus";
	if (!NativeMemory::Peek(box + InputEnabledOffset, enabled) || !enabled) return "the box takes no input";
	if (!CallBeginEdit(box)) return "begin-edit faulted";
	return NativeMemory::Peek(g_activeInput, editor) && editor == box ? nullptr : "begin-edit left no editor";
}
bool SelectAt(NativeUi::Focus focus, uint64_t selection) {
	if (!Available() || !NativeUi::Visible(focus.panel) || !NativeUi::Visible(focus.widget)) return false;
	uintptr_t owner = 0, vtable = 0, select = 0;
	Rect rect{};
	if (!NativeMemory::Peek(focus.widget + OwnerPanelOffset, owner) || owner != focus.panel
		|| !NativeMemory::Peek(focus.widget, vtable) || !NativeMemory::Peek(vtable + SelectSlot, select)
		|| select != g_base + SelectRva || !ReadRectAt(focus.widget, selection, rect)) return false;
	return SelectNative(focus.widget, rect, selection);
}
namespace {
bool CallSelect(uintptr_t widget, uint64_t selection) noexcept {
	__try {
		(void)reinterpret_cast<bool(*)(uintptr_t, uint64_t)>(g_base + SelectRva)(widget, selection);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
bool SelectInPlace(uintptr_t widget) {
	uintptr_t vtable = 0, select = 0;
	return Available() && FocusManager() && NativeUi::Visible(widget) && Owner(widget)
		&& NativeMemory::Peek(widget, vtable) && NativeMemory::Peek(vtable + SelectSlot, select) && select == g_base + SelectRva
		&& CallSelect(widget, NativeUi::FocusSelection(widget));
}
bool Select(NativeUi::Focus focus) {
	if (!Available() || !NativeUi::Visible(focus.panel) || !NativeUi::Visible(focus.widget)) return false;
	uintptr_t owner = 0, vtable = 0, select = 0;
	Rect rect{};
	if (!NativeMemory::Peek(focus.widget + OwnerPanelOffset, owner) || owner != focus.panel
		|| !NativeMemory::Peek(focus.widget, vtable) || !NativeMemory::Peek(vtable + SelectSlot, select)
		|| select != g_base + SelectRva || !ReadRect(focus.widget, rect)) return false;
	return SelectNative(focus.widget, rect, NativeUi::FocusSelection(focus.widget));
}
}
