#pragma once

#include "click_modifiers.h"
#include "grid_jump.h"
#include "input_direction.h"
#include "keyboard_menu.h"
#include "text_field_edit.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

// The keys of an open menu: which went down, whether the loader delivered them, they were
// seen directly or the game's window was told of them, and which are kept from the game.
// What a key does is keyboard_menu.cpp's. docs/keyboard-play.md
namespace D2RAccess::MenuKeys {
bool Down(int key);
// Whether the game's window is in front.
bool Foreground();

// Watches the messages of the game's window, once it is in front. The Keep functions
// say what the watch keeps from it; UI thread.
void Hook(const D2RL::PluginContext* context);
// What is typed changes no box until the player types in it: letters, Space, Backspace, Delete and the clipboard's
// keys. A box can have the game's focus wherever the cursor is, and character creation's takes them without it (READ).
void KeepLetters(bool keep);
// While the key that began the typing is still down, what it repeats is no text.
void KeepRepeats(bool keep);
// Up, Down and Tab leave the box the cursor types in, and the menu behind it hears none of them.
void KeepBoxMoves(bool keep);
// Character select moves its own selection with up and down too, so the cursor
// walking the buttons beside the list changed the character (a tester, 2026-10-17).
// `sideways`: left and right as well, while the mod's settings list has them all.
void KeepArrows(bool keep, bool sideways = false);
// The last key that moves in a text, or takes from it, to have gone to the game since the last call.
TextField::CaretKey TakeCaretKey();
// Tab walks a menu of no set order before a game too, where the loader delivers none.
void WalkWithTab(bool walk);
// The game's own Up or Down, past everything kept here: it raises or lowers the number in a numeric box.
bool GiveArrow(bool up);
// A menu in a set order has the arrows, Home, End and Tab to itself. Tab is a key of the menu only while
// this is on: the loader delivers none before a game.
void KeepOrderKeys(bool keep);
// Home and End are the settings list's while it is open over a menu.
void KeepEnds(bool keep);
// The loader's center leaves character select listening underneath it.
void KeepNoticeKeys(bool keep);
bool KeepingNoticeKeys();
// Enter or Escape pressed over the loader's center since this was last asked, 0 for neither.
unsigned TakeNoticeAction();
// Escape is kept while the list of skills is open: the game would open the pause menu over it (escape_key.h).
void KeepListEscape(bool keep);
// Escape pressed over the list since this was last asked.
bool TakeShutList();
// Enter is kept while the cursor or the mod's settings list answers with it: the game would say a dialog's "yes" or begin
// a game (dialog_answer.h).
void KeepAnswer(bool keep);
// Space, Backspace, PageUp and PageDown are the settings list's before a game starts, when the loader doesn't keep them,
// and reach nothing behind the multiplayer window.
void KeepListKeys(bool keep);
// Enter pressed over it since this was last asked.
bool TakeAnswer();
// Enter pressed and left to the game since this was last asked.
bool TakeLeftEnter();
// Whether a key but A, Enter, Shift, Control and Alt went down since this was last asked, as the game's window was told:
// it ends a question about a press.
bool TakeOtherKey();
// A box of text is typed in, which has the keys that type. Typing: any thread. `box`: the one the cursor types in; a
// letter that would go to another, whose focus the loader's form has just taken, waits until ReturnHeld. Without that a
// letter of a password could land in the game's name, which everyone sees.
void SetTyping(bool typing, uintptr_t box = 0);
bool Typing();
// Enter or Escape pressed in the box since this was last asked, 0 for neither.
unsigned TakeLeaveBox();
// Letters the game was given while a box was typed in, and presses of Ctrl+V whoever got them, since last asked.
uint32_t TakeTyped();
uint32_t TakePasted();
// The box has the keys again: what waited is given to it, in its order.
void ReturnHeld();

// Whether a key of the menu that types nothing went down since this was last asked: an arrow, or
// also PageUp, PageDown, Home, End and Tab. For when the menus' own watch does not run.
bool WentDown(bool arrowsOnly);

// A key as the loader delivered it, with its binding's modifier. Any thread.
void Deliver(KeyboardMenu::Act act, D2RL::Input::Modifier with = D2RL::Input::Modifier::None);
// Shift, Ctrl and Alt as they are down now, and as they were when `act` was pressed: a click must not wait to ask.
ClickModifiers::Keys HeldKeys();
ClickModifiers::Keys PressedWith(KeyboardMenu::Act act);
// A press of A or D is anew when its key has come up since the last one that was (press_gate.h); `act` is the click's.
bool Anew(KeyboardMenu::Act act);
// A click's key has come up, as the loader or the game's window reports it. Any thread.
void CameUp(KeyboardMenu::Act act);
// The keys of the menu seen directly. One the loader delivers is the loader's;
// one it does not, on a screen where it delivers none, is acted on from here.
// `menu` names the open panels, for the log.
void Watch(const D2RL::PluginContext* context, uint64_t now, bool typing, bool dead, const std::string& menu);
inline constexpr size_t Acts = 19;
// The acts asked for since this was last asked, a bit for each.
uint32_t TakePending();

// The arrows since the last update: `go` is called for each that steps now, a held one again at its
// pace. While `turning`, which `go` can bring about, a step is owed instead and made once it stops.
// `held`: the step is a repeat of a key held down.
void Arrows(const D2RL::PluginContext* context, uint64_t now, const std::function<bool()>& turning,
	const std::function<void(GridJump::Direction direction, InputDirection::StickPush push, bool held)>& go);

// With no menu: nothing is kept from the game, and what is held or was pressed is no key of the next menu's.
void KeepNothing();
void Idle();
void Reset();

// See keyboard_menu.h.
bool ArrowRepeat();
void SetArrowRepeat(bool on);
bool ArrowGuard();
void SetArrowGuard(bool on);
}
