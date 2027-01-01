#pragma once

#include "menu_cursor.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The keyboard's cursor on the open menu (menu_model.h), and its only owner: where it is, how it lands with the
// pointer and the readers following, and what is said of its place. Where a step goes is menu_parts.h's to say, or
// menu_nearest.h's in a menu that has panels with no part. The keys that act on the place are menu_actions.h.
// UI thread. docs/menus.md
namespace D2RAccess::MenuCursorService {
void BeginTick(uint64_t now);
// The cursor is the keyboard's; false while a pad has the menu.
bool Engaged();
void Engage();
void Release(const D2RL::PluginContext* context, const char* reason);
void Reset();

// Where the cursor is, widget 0 while it is nowhere.
const MenuCursor::Place& At();
// The open panels by name, each followed by a space.
const std::string& Menu();
// Whether a key brought the cursor where it is, or turned its tab; false while it stands where the menu was entered.
bool Moved();
// How many keys have moved the cursor, a tab's turn among them. Only whether it is the same is of use.
uint32_t KeyMoves();
// Whether the pointer went to where the cursor is.
bool Landed();
// Whether an item was in hand when the pointer was last placed.
bool Holding();
// Whether the wheel is turning a list, or a tab is opening, for the cursor: a step waits for it.
bool Turning();

// The menu as it is now, and the cursor on it: where it was if that still stands, at the menu's
// entrance otherwise. One left where the menu was entered follows the menu until a key moves it.
// `key`: a key asks where the cursor is, and has its answer at once.
void Refresh(const D2RL::PluginContext* context, uint64_t now, bool key = false);
void RefreshIfDue(const D2RL::PluginContext* context, uint64_t now);
// When the menu is looked at again. 0 for the next update.
void RefreshAt(uint64_t when);
// Not in this update, whatever else asks for it, but in the next.
void HoldOff();
// A click or an order was given: the menu is looked at in each update until what it changes shows (menu_answer.h).
// `panel`: how the name of the window begins that it is to open, which is waited for.
void LookOut(uint64_t now, std::string_view panel = {});

// `held`: the arrow repeats by being held.
void Step(const D2RL::PluginContext* context, uint64_t now, MenuCursor::Direction direction, bool held);
// Tab and Shift+Tab: the next and previous list of a menu in a set order (menu_parts.h), else the
// next and previous item or skill (MenuCursor::List).
void StepList(const D2RL::PluginContext* context, uint64_t now, int delta);
// Home and End in a menu of a set order: the first or last of the list. False in any other menu.
bool Jump(const D2RL::PluginContext* context, uint64_t now, bool last);
// The steps back are forgotten: a tab or another menu is not a step.
void ForgetPath();
// The cursor taken to be there already, with nothing moved or said: the tab it stands on was changed.
void Follow(const MenuCursor::Place& place);
// The cursor is nowhere until the next look finds it a place.
void Leave();
// What a step began and the wheel finishes: every update.
void Scrolled(const D2RL::PluginContext* context, uint64_t now);
void EdgeTurned(const D2RL::PluginContext* context, uint64_t now);
// After the readers have had their turn: what they left unsaid.
void NameIfSilent(const D2RL::PluginContext* context);

// What was said of where the cursor is, again: by the reader that said it, or
// by the cursor when it named the place itself. In a menu of a set order, with the place in its list.
void SayAgain(const D2RL::PluginContext* context);
// Page Up and Down where the cursor's list is behind a tab: the next and previous such list. False anywhere else.
bool TurnTab(const D2RL::PluginContext* context, uint64_t now, int delta);
// U and Shift+U: the next or previous usable place, or with an empty hand the room left.
void Usable(const D2RL::PluginContext* context, uint64_t now, bool back);
// The place is named here too unless a reader names it first: for the readers when they are told to say it again.
void NameAgain();
// A tab is named as it opens, and heard out before the cursor names the first place of its page.
// `readerSays`: a reader says the page shown, so the name is said here only if none has once they have looked
// (CursorVoice; the skill tree's branch and its points, InteractionReader).
void SayTab(const std::string& name, bool onTab, bool readerSays = false);
// The character the delete button acts on: the row the list has chosen, the row the cursor last
// walked over when it came to the button by the arrows.
void NoteDeletion();

// When play goes on the pointer rests in the window's bottom corner. Over the world the game
// names what is under it; over the HUD a skill key's press never reaches a quick cast; at the
// bottom edge the game drops its target (docs/keyboard-play.md#the-pointer-at-rest).
bool Park(const D2RL::PluginContext* context);
bool ParkOwed();
}
