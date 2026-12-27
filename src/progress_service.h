#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// Says a level the player gained, with the points to spend, and what became of a skill point spent.
// UI thread only. docs/progression.md
namespace D2RAccess::ProgressService {
void Tick(const D2RL::PluginContext* context, uint64_t now);
// The cursor clicked a skill of the skill tree.
void Clicked(uintptr_t widget, uint64_t now);
// The game is about to ask the server for a point in the skill that has the focus (UseSkillPoint).
void Sent(uint64_t now);
// Whether an outcome was said just now: the skill's description changes with it, and reading that
// again would cut it off.
bool JustSaid(uint64_t now);
bool LevelNews();
void SetLevelNews(bool enabled);
void Reset() noexcept;
}
