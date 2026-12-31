#pragma once
#include <D2RLPlugin/api.h>
#include "native_ui.h"

namespace D2RAccess::NativePointer {
bool Initialize(const D2RL::PluginContext* context);
bool Available();
// UI thread: move the real cursor to the native focus rectangle, then select. Refused while the player is in another
// window. In test mode (test_mode.h) the game is told of the move by itself and the real cursor stays.
bool Select(NativeUi::Focus focus);
// The same for one place inside a widget that holds several, such as a cell of
// an inventory grid: `selection` is the place, as FocusSelection reads it.
bool SelectAt(NativeUi::Focus focus, uint64_t selection);
// Selects the widget on the place it has and gives it the game's focus, as a mouse click on it does, with the pointer
// left where it is. True when the game was asked: what it did is to be looked at.
bool SelectInPlace(uintptr_t widget);
// Screen position for general/granted skill buttons whose names have no cell.
NativeUi::Cell Position(uintptr_t widget);
// The same guarded focus geometry is shared by runtime-created menus.
std::optional<NativeUi::Rect> FocusRect(uintptr_t widget);
// The rectangle of one place inside a widget that holds several, such as a
// cell of an inventory grid. With an item in hand the game gives the rectangle
// the pointer has to be in the middle of for the item to begin on that cell.
std::optional<NativeUi::Rect> RectAt(uintptr_t widget, uint64_t selection);
// Puts the game's mouse on a point of the UI and the real pointer with it; no
// widget is selected. The keyboard's menu cursor: docs/keyboard-play.md. False while the player is in another window,
// and always in test mode.
bool PlacePointer(NativeUi::Cell point) noexcept;
// True when D2R's native window mouse event queue (0x120A2F0) passed its byte check.
bool CanDispatchMouse();
// Queue mouse events directly into D2R's window event handler for controls clipped
// outside a window smaller than D2R's minimum 1280x720 UI canvas.
void SetDirectMouseCanvas(NativeUi::Cell bounds) noexcept;
bool DispatchMouseMove(void* window, NativeUi::Cell point) noexcept;
// What the game calls a button in such an event. Its window procedure turns the messages of Windows into left 1,
// middle 2, right 4 and the side buttons 8 and 0x10 (0x1207CB0, READ in 3.4.95041).
constexpr int64_t EventButton(bool right) { return right ? 4 : 1; }
bool DispatchMouseButton(void* window, bool right, bool down, NativeUi::Cell point) noexcept;
bool DispatchMouseWheel(void* window, int notches, NativeUi::Cell point) noexcept;
// The panel a focusable widget belongs to, as the game's own focus names it; 0 when unreadable.
uintptr_t Owner(uintptr_t widget);
// Null when the native text-editing state cannot be verified.
std::optional<bool> TextEditing();
// The text box the game is typing into when it belongs to `panel`, else 0.
uintptr_t ActiveTextInput(uintptr_t panel);
// The editor that takes typed text whatever has focus, and the panel it belongs to:
// the chat box leaves the focus on its candidate list (a tester, 2026-10-14). 0 when none is shown.
uintptr_t AnyActiveTextInput(uintptr_t& owner);
// Starts the game's own editing of the focused text box, as its A does when it works:
// the box becomes the active editor and typed keys reach it. Null when it did, else why not.
const char* BeginEdit(uintptr_t box);
// The widget the game has under its pointer: worked out as the pointer is put there (READ, 0x8676E0; SEEN in 111 of 112
// landings, the other a child of the one meant). Not `known` without the game's code.
struct Hover { bool known = false; uintptr_t widget = 0; };
Hover Hovered();
// How many presses and releases of either button the game has begun to handle, the player's own among them. It is done
// with one by the next update of the mod. They stand still when the game's code is not the one we know.
unsigned Presses();
unsigned Releases();
// Temporarily stop the game's analog cursor update during a D-pad gesture.
void HoldCursor(bool hold);
}
