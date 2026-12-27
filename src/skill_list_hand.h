#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// Whose hand the list of skills is for. It is one panel for both hands and has no title, so the hand is said
// as the list opens and whenever it changes to the other, ahead of the skill the cursor lands on. UI thread.
// docs/skill-hotkeys.md#assigning
namespace D2RAccess::SkillListHand {
// `menu`: the open panels by name, each followed by a space (MenuCursorService::Menu).
void Watch(const D2RL::PluginContext* context, uint64_t now, const std::string& menu);
void Reset();
}
