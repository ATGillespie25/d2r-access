#pragma once

#include <D2RLPlugin/api.h>

#include <string_view>

// The keyboard in a menu. In keyboard mode the game keeps no focused widget
// (MEASURED 2026-09-27), so the mod keeps a cursor of its own and acts through
// the mouse, as the user's Diablo mod does (the user, 2026-09-27):
//
//   arrows                   move the cursor: on the main menu and dialogs through lists
//                            in a set order (menu_order.h), elsewhere control to control
//                            by where they are drawn, and by item inside a grid of items
//                            (menu_cursor.h). The pointer is put on the middle
//                            of what the cursor is on, so the game shows its
//                            tooltip, and the readers read the cursor as they
//                            read the controller's focus (NativeUi::SetCursor).
//   A, D                     left click, right click, where the cursor is (the
//                            user, 2026-09-27: A and D in a menu). With Shift or Ctrl
//                            held the game sees the click with it: Shift + left
//                            click equips, Ctrl + left click sells, moves or
//                            drops (the game's own hints say which).
//   Ctrl + arrows            read line by line: up and down a line, left and
//                            right the first and the last (InputDirection::PostLineStep).
//   PageUp, PageDown         the tab before and after, in a menu that has tabs; where the tab is a list of its
//                            own (the skill tree), the list before and after.
//   Alt+PageUp/PageDown      the shared stash's page before and after; Ctrl+Shift ten pages.
//   Home, End                the first and last of the list in a set order, and of the settings list over a
//                            menu; elsewhere the menu before and after.
//   Ctrl+Tab, Ctrl+Shift+Tab the menu after and before: character, inventory, skill tree, quest log, game menu.
//   U, Shift+U               the next, the previous usable place: a free one for the item in hand, or with an
//                            empty hand the room there is.
//   backslash                say it again (Home says it again in play); in a set order,
//                            with the place in the list.
//   Delete                   on a character of the list, the game's own delete button: the arrows
//                            would reach it only by choosing every row on the way.
//   Tab, Shift+Tab           in a set order, the next and previous list; else the next and
//                            previous item or skill, as a list (Ctrl+S menu-tab-list).
//   Alt+S, Alt+A             with the list of skills open: the right hand's, the left hand's, or
//                            shut. In any other menu Alt+S sorts and Alt+A is the left click with
//                            Alt; in play they open the list. The hand is said as it opens.
//   Alt+Q, Alt+C             the quest log, the character screen: open or shut, in play as well.
//
// A and D hold the mouse button as long as they are held, for the game's press-and-hold buttons.
// A list that scrolls is walked row by row: the wheel brings a row out of view in before the
// pointer goes to it, and the pointer never leaves the game's window. A panel that takes every
// click (the options, the pause menu) is the whole menu, and closing it brings the cursor back.
//
// With an item in hand the cursor goes cell by cell: where the item would be
// put down matters cell by cell. A connected pad is not touched; with one
// connected the cursor wakes only when an arrow key is pressed, and a pad used
// gives the menu back to the game's controller focus, a pad plugged in late included.
// docs/keyboard-play.md
namespace D2RAccess::KeyboardMenu {
// The last four are the shared stash's pages: Alt+PageUp/PageDown by one, Ctrl+Shift by ten (docs/stash-pages.md).
enum class Act { ClickLeft, ClickRight, TabPrevious, TabNext, MenuPrevious, MenuNext, SayAgain, Detail,
	PagePrevious, PageNext, PageBack, PageForward, DeleteRow, ListPrevious, ListNext,
	Usable, UsablePrevious, PanelPrevious, PanelNext };

// After KeyboardService::Tick and before the readers, so what is read is
// where the cursor ends up.
void Tick(const D2RL::PluginContext* context);
void Reset();
// The keys above are switched off: a check of the start failed, or the native hooks are off.
bool Off();
// True while a menu is up and the keys above are the menu's.
bool Active();
// True while the keyboard's cursor has the menu: no pad is connected, or an
// arrow key took it. A pad player's menus are up (Active) but never engaged. UI thread.
bool Engaged();
// Whether a held arrow steps again (Ctrl+S `menu-arrow-repeat`, on). The pace is the mod's,
// or Windows' keyboard repeat and FilterKeys where they are slower (key_repeat.h). Any thread.
bool ArrowRepeat();
void SetArrowRepeat(bool on);
// Ctrl+S `menu-arrow-guard`, off: an arrow pressed again within KeyRepeat::GuardBounceMs of
// coming up, or pressed while another arrow is down, does nothing. For players whose hand
// bounces on a key or brushes the next one. Any thread.
bool ArrowGuard();
void SetArrowGuard(bool on);
// Ctrl+S `menu-tab-list`, on: Tab and Shift+Tab step through the items and skills of the menu as a
// list, empty cells skipped (MenuCursor::List). Off, Tab is the game's in a menu. Any thread.
bool TabList();
void SetTabList(bool on);
// Ctrl+S `menu-arrow-return`, off: the arrow opposite to the last step made returns to where it
// came from, retracing the path step by step, so down, down, up, up leads back. Any thread.
bool ArrowReturn();
void SetArrowReturn(bool on);
// True while the cursor is on a box of text. The keys that type, alone or with
// Shift, are the box's then, and so are the left and right arrows; up and down
// leave the box. Any thread.
bool Typing();
// A key of the menu as the loader delivered it. The same keys are watched
// directly as well, for the screens where the loader delivers none. `with`: the binding's modifier, for a click.
void Deliver(Act act, D2RL::Input::Modifier with = D2RL::Input::Modifier::None);
// A click on a button of the open menu by the name its layout gives it, for a
// key that presses it for the player. False when it is not shown.
bool Press(const D2RL::PluginContext* context, std::string_view button);
// A click on the HUD's own button for one of the game's screens, which opens it, or shuts it when it is
// open. In play as in a menu. False when the button is not shown, gives no rectangle, or is covered by
// something that takes every click.
enum class GameScreen { QuestLog, Character, RightSkills, LeftSkills };
bool Screen(const D2RL::PluginContext* context, GameScreen screen);
// The key of a click has come up, as the loader reports it: the next press of it is anew. Any thread.
void LetGo(Act act);
// The game's own filling of the belt from the inventory (native_belt_fill.h),
// while the belt is in the menu; what came of it is said (belt_fill.h). False when
// the game can't be asked or the belt is not in the menu.
bool FillBelt(const D2RL::PluginContext* context);
// The game's own sorting (native_sort.h) of the grid the cursor is in, or of
// the player's inventory when it is in none, with what came of it said (sort_report.h).
// False when there is no grid or it could not be asked. What is under the cursor
// afterwards is read as any move is.
bool Sort(const D2RL::PluginContext* context);
// The cursor is yet to land on the dialog that has the menu.
bool Landing();
}
