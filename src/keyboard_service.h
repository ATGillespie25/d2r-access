#pragma once

#include "play_command.h"
#include "waiting_order.h"

#include <D2RLPlugin/api.h>

// Keyboard play: the keys that walk, fight, retreat and explore, and the keys
// that stand in for the pad's reading gestures. The character acts through the
// game's own player command (native_actions.h), never through an imitated
// controller, so a pad that is connected keeps working untouched.
//
// In play:
//   arrows            walk while held
//   Q E R A D G C V   cast the skill of the game's slots 1 to 8 at the current target; held, on and on.
//                     Shift: without walking (skill_key_service.h). In a menu A and D click (keyboard_menu.h),
//                     and in a list of skills Shift assigns (skill_assign_service.h)
//   W / S             walk toward the current target / back away from the enemies while held
//                     (steer_service.h)
//   Tab H J K L ; '   the next monster, unexplored ground, dropped item, object, way out,
//                     player, townsperson as the current target; Shift: back one
//   F                 act on the current target (current_target.h), however far: use it, strike an
//                     enemy once, walk to a friend or a place; with none, use the nearest thing.
//                     Shift+F strikes from where the character stands
//   Alt+Q, Alt+C      the quest log, the character screen
//   Alt+S, Alt+A      the list of skills for the right hand, the left hand
//   Alt+R             run or walk
//   Shift+Home        walk to the current target
//   ,                 describe the current target; held with a skill key, that skill (describe_service.h)
//   Ctrl+R            walk back to the way the player came into the level
//   End               stop; with nothing under way, let go of the target
//   Ctrl+Y            the ways out of this room
// Reading, everywhere (the pad's right stick):
//   PageUp, PageDown            previous / next: objects in play, lines in a menu
//   Ctrl+PageUp, Ctrl+PageDown  categories in play; first / last, or aside, in a menu
//   Shift+PageUp, Shift+PageDown  compare: the item in full / the one equipped
//   Home                        say it again
// In a menu PageUp, PageDown, Home and End are the menu's (keyboard_menu.h):
// the tab before and after, the menu before and after. Ctrl with an arrow key
// reads line by line there.
// Keys that press a button of the open menu for the player:
//   Ctrl+R            repair all, at a merchant who repairs
//   Shift+R           repair, the same
//   Alt+T             transmute, in the Horadric Cube
//   Alt+S             sort the grid the cursor is in (native_sort.h)
// Settings, everywhere:
//   Ctrl+S            open or close the list of the mod's switches
//   PageUp, PageDown  previous / next switch while it is open
//   Space             change the switch
namespace D2RAccess::KeyboardService {
bool Register(const D2RL::PluginContext* context, bool nativeHooks);
// Right after InputDirection::Poll: what it posts is for this update's readers.
void Tick(const D2RL::PluginContext* context);
// UI callback recovery: drop pending actions/selection and stop mod movement.
// Does not allocate, speak, or discard learned map/exploration state.
void CancelAfterFault() noexcept;
void Unregister();
// In a game and in play, as of the last update: the keys act on the world.
bool Playing();
// The one order that can't be carried out yet, for WayOut, which knows when a way out may be used. UI thread.
WaitingOrder& Waiting();
// The list of the mod's switches is open and steps with PageUp and PageDown.
bool SettingsOpen();
// The game's list of skills is open, as of the last update. Any thread.
bool SkillListOpen();
// A command for the next update, whatever asked for it. Any thread.
void Post(Play::Command command);
// Holds a command (Play::Holds) or lets go of it, for a device that has no key. Any thread.
void Hold(Play::Command command, bool down);
// The same as Post, kept until the game is in play: the console it is typed in is not.
void PostInPlay(Play::Command command);
}
