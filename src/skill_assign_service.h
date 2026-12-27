#pragma once

#include "play_command.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The list of skills by ear: Shift with a skill key puts the skill under the cursor into that key's slot,
// and every change of the eight slots made there is said, whatever made it. UI thread only.
// docs/skill-hotkeys.md#assigning
namespace D2RAccess::SkillAssignService {
// Every update. `open`: the list of skills is; `command`: what was asked for.
void Tick(const D2RL::PluginContext* context, bool open, Play::Command command, uint64_t now);
void Reset() noexcept;
// Whether a change was said just now: the list's own "Fire Bolt. Assigned to Q", which changes with the
// slot, then repeats it and would cut it off.
bool JustSaid(uint64_t now);
// The key that casts `skill` now, as the player has it bound; "" when no slot of the eight holds it.
std::string KeyFor(int skill);
}
