#pragma once

#include <D2RLPlugin/api.h>

#include <string>

// What a test's set-up has made, read back by the mod's own readers. For test mode alone; UI thread only.
// docs/testing.md#set-ups-by-the-loader
namespace D2RAccess::SituationLook {
// Where the player stands, its life, points and gold, the enemies, what lies on the ground and in the bag, and which
// ground around is open.
std::string Now(const D2RL::PluginContext* context);
// Before a set-up: from now on, what changes goes to the log, with how many updates and turns of the game it took.
void Begin(const D2RL::PluginContext* context);
// Each update. One in which a level loads does not count.
void Tick(const D2RL::PluginContext* context);
bool Runs();
void End();
}
