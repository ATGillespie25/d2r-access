#pragma once

#include "click_modifiers.h"
#include "native_ui.h"

#include <cstdint>

// The mouse as the keyboard's hand in a menu. In keyboard mode every act in a
// menu is a mouse act to the game: a click on a button or a tab, a click on an
// item to pick it up, a click with Shift or Ctrl held to equip or sell it. The
// mod puts the pointer on what its own cursor is on and clicks there, as the
// user's Diablo mod does (the user, 2026-09-27). docs/keyboard-play.md
//
// The steps of a click are kept in a short queue that Tick works through, each as soon as the game has had the one
// before: the pointer is put there and the button goes down in one update, once the game knows a widget under it, and
// comes up in the next, once the game has had the press. The next step, and Busy, wait until it has had the release.
// So a click takes an update, and as many more as the game needs. UI thread only. docs/menus.md#how-soon-a-menu-answers
namespace D2RAccess::MenuMouse {
enum class Button { Left, Right };

// True when a point of the game's UI canvas lies within the addressable bounds (the window's client
// rect, or D2R's clamped 1280x720 UiCanvas when native window mouse dispatch is verified) and the game
// window is in front: the real pointer never leaves the window.
bool Within(NativeUi::Cell point);
// The foreground game window's client size in physical pixels; zero while not in front.
NativeUi::Cell ClientSize();
// True when the last Place targeted a clipped UiCanvas control through native window mouse dispatch.
bool Direct();
// A small rectangle in the client's bottom-left corner; no size while the game is not in front.
NativeUi::Rect BottomCorner();
// True when the pointer stands on a point of the game's client pixels.
bool At(NativeUi::Cell point);
// Whether the game moves the pointer when asked: put a step beside `point`, then back on it.
// For a pointer that may stand on the point already where the layout's units are not pixels
// (legacy graphics, docs/legacy-graphics.md). The pointer ends on the point.
bool Answers(NativeUi::Cell point);
// The pointer on the middle of the rectangle, now, or on the part of it nearest the middle that a
// screen shows: a window can hang off the screen (2026-11-03, a game at 307,133 and 2560 wide).
// When the control lies outside the client rect on a window smaller than D2R's 1280x720 UiCanvas,
// falls back to native window mouse dispatch when verified. False when none of it can be reached.
bool Place(const NativeUi::Rect& rect);
// A move of two pixels and back, as a hand on the mouse makes: Place moves the
// pointer without an input event, and the game kept its hover where it was.
// MEASURED 2026-09-28: skills showed no tooltip and took no F-key until this
// (the user: "key binding is working now"); a waypoint was read with the Close
// button's tooltip. A relative move of one count changed nothing (03:25).
// Given after every landing of the cursor.
void Nudge();
// A click where the pointer is. With a key, the button stays down until that key is let go, for the game's one
// press-and-hold button (deleting a character). `with`: the keys the click was asked for with,
// which the game sees held from the update before the press until it has had the release, however soon the player let go.
void Click(Button button, int heldBy = 0, ClickModifiers::Keys with = {});
// The pointer on the rectangle, a click there, and the pointer back on
// `after` when that has any size: a key that presses a button for the player.
void ClickAt(const NativeUi::Rect& rect, Button button, const NativeUi::Rect& after = {}, int heldBy = 0, ClickModifiers::Keys with = {});
// Two clicks there, which a list's row takes for one that acts on it if the second press is handled within 500 ms of the
// first (docs/engine-facts.md#a-list-row-and-its-two-clicks). Outside test mode this is ClickAt twice. In test mode the
// updates can be so far apart that those come too late, so both presses go to the game in one update; and they wait until
// a click before them is too old to be taken for the first, or the row would be acted on twice.
void ClickTwiceAt(const NativeUi::Rect& rect, Button button);
// The pointer on the rectangle and the wheel turned there, up for a positive number of notches. When the list has moved
// is not known here: MenuAnswer::ListTurn.
void WheelAt(const NativeUi::Rect& rect, int notches);
// The pointer on the rectangle once every step that waits is done.
void PlaceAfter(const NativeUi::Rect& rect);
// True while steps wait or the game has yet to have the last release: what the pointer is on is about to change.
bool Busy();
void Tick(uint64_t now);
void Reset();
}
