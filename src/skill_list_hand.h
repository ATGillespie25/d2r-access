#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// Whose hand the list of skills is for. It is one panel for both hands and has no title, so the hand is said
// as the list opens and whenever it changes to the other, ahead of the skill the cursor lands on. UI thread.
// docs/skill-hotkeys.md#assigning
namespace D2RAccess::SkillListHand {
// `menu`: the open panels by name, each followed by a space (MenuCursorService::Menu).
void Watch(const D2RL::PluginContext* context, const std::string& menu);
// A skill of the list was clicked: which hand has it now is said, or that it was refused.
void Clicked(const D2RL::PluginContext* context, uintptr_t icon, uint64_t now);
// Every update, in play too: the list shuts on a choice, and the hand may follow.
void Tick(const D2RL::PluginContext* context, uint64_t now);
void Reset();
// A skill clicked in the list is not yet in the hand or refused.
bool Owes();
}
