#pragma once

#include "native_actions.h"

#include <D2RLPlugin/api.h>
#include <cstdint>
#include <optional>
#include <vector>

// Observes the game's own keyboard skill hotkeys without consuming them. The hooks copy ids only;
// names and speech belong on the UI tick. docs/skill-hotkeys.md
namespace D2RAccess::NativeSkillHotkeys {
struct Event { int slot = -1, skill = -1; bool quickCast = false; };
// Off, with one log line, when a fingerprint or hook fails; needs NativeSkillBar::Initialize first.
bool Initialize(const D2RL::PluginContext* context);
// What is to become of a quick cast the game would send where the pointer is.
enum class QuickAim {
	Leave,    // nothing to aim: the game's own way
	Aimed,    // the game was given a target to hold for that cast (NativeHover::Hold)
	Withhold, // nobody to aim at, and said so: the game does not hear of the press
};
// Asked with the skill as a quick cast key goes down. `cast` is told the skill once the game has put it
// in hand, for what it cannot aim itself.
void SetQuickAim(QuickAim (*aim)(int skill), void (*cast)(int skill));
// Whether SelectSlot can be called at all.
bool CanSelect();
// Asks the game for the skill of `slot` (0 to 15) as its own key would. In play it goes into the hand it
// was assigned for; what comes of it shows in the hands some updates later. False when the game did not
// take it. No key was pressed, so nobody is told of it by Take. UI thread only.
bool SelectSlot(int slot);
// The hand the skill of `slot` was assigned for, which SelectSlot puts it into whatever the other holds; none when that cannot be read.
std::optional<NativeActions::Hand> SlotHand(int slot);
// Whether Hold can be called at all.
bool CanHold();
// Asks the game to put `skill` into `hand`, as its own quick cast gives a hand back a skill that stands in no slot.
// False when the character has no such skill or the game did not take it. UI thread only.
bool Hold(NativeActions::Hand hand, int skill);
// Whether AssignSlot can be called at all.
bool CanAssign();
// Puts the skill of `icon`, an icon of the open list of skills (NativeSkillIcons::InList), into `slot`
// (0 to 15) for the hand the list is open for, an empty slot too. The pointer plays no part, and the slot
// holds the skill when this returns. False when the game did not take it. UI thread only.
bool AssignSlot(uintptr_t icon, int slot);
// Events since the last call, oldest first. UI thread.
std::vector<Event> Take();
}
