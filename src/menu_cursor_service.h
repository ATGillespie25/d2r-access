#pragma once

#include "menu_cursor.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The keyboard's cursor on the open menu (menu_model.h): where it is, how it steps
// (menu_order_service.h decides where to in a menu of a set order, menu_cursor.h in any other), how it lands with the pointer and the readers following,
// and what is said of its place when no reader says it. The keys that act on the
// place are menu_actions.h. UI thread. docs/keyboard-play.md
namespace D2RAccess::MenuCursorService {
void BeginTick();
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
// Whether the pointer went to where the cursor is.
bool Landed();
// Whether an item was in hand when the pointer was last placed.
bool Holding();
// Whether the wheel is turning a list for the cursor: a step waits for it.
bool Turning();

// The menu as it is now, and the cursor on it: where it was if that still stands, at the menu's
// entrance otherwise. One left where the menu was entered follows the menu until a key moves it.
void Refresh(const D2RL::PluginContext* context, uint64_t now);
void RefreshIfDue(const D2RL::PluginContext* context, uint64_t now);
// When the menu is looked at again: a click takes a moment to change it. 0 for the next update.
void RefreshAt(uint64_t when);

// `held`: the arrow repeats by being held.
void Step(const D2RL::PluginContext* context, uint64_t now, MenuCursor::Direction direction, bool held);
// Tab and Shift+Tab: the next and previous list of a menu in a set order (menu_order_service.h), else the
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
// What a step began and the wheel, or the readers' silence, finishes: every update.
void Scrolled(const D2RL::PluginContext* context, uint64_t now);
void EdgeTurned(const D2RL::PluginContext* context, uint64_t now);
void NameIfSilent(const D2RL::PluginContext* context, uint64_t now);

// What was said of where the cursor is, again: by the reader that said it, or
// by the cursor when it named the place itself. In a menu of a set order, with the place in its list.
void SayAgain(const D2RL::PluginContext* context, uint64_t now);
// The place is named here too unless a reader names it first: for the readers when they are told to say it again.
void NameAgain(uint64_t now);
// A tab is named as it opens, and heard out before the cursor names the first place of its page.
// `readerSays`: a reader says the page shown, so the name is said here only if none has by
// CursorVoice's SilenceMs (the skill tree's branch and its points, InteractionReader).
void SayTab(uint64_t now, const std::string& name, bool onTab, bool readerSays = false);
// The character the delete button acts on: the row the list has chosen, the row the cursor last
// walked over when it came to the button by the arrows.
void NoteDeletion();

// The last click that went to a row of a list that tells choosing from acting; widget 0 forgets it.
void NoteRowClick(uintptr_t widget, uint64_t now);
bool RowJustClicked(uintptr_t widget, uint64_t now);

// When play goes on the pointer rests in the window's bottom corner. Over the world the game
// names what is under it; over the HUD a skill key's press never reaches a quick cast; at the
// bottom edge the game drops its target (docs/keyboard-play.md#the-pointer-at-rest).
bool Park(const D2RL::PluginContext* context);
bool ParkOwed();

// See keyboard_menu.h.
bool ArrowReturn();
void SetArrowReturn(bool on);
}
