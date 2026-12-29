#pragma once

#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// Logs where a Teleport cast put the player (docs/teleport.md). What the player hears of a cast is ActWatch's.
namespace D2RAccess::HopWatch {
void Register(const D2RL::PluginContext* context);
void Reset();
// A cast of the player's was sent. Those repeated from the same spot have one line, in the first one's time. UI thread.
void Cast(CollisionWorld::Position from, CollisionWorld::Position aim, std::string label);
void Tick(const Play::Lifecycle& state, uint64_t now);
}
