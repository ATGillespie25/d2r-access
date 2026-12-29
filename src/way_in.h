#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// The way the player came into the level, which Ctrl+R walks back to: where they first stood in it and what
// they came through, and the same of the last hop within it. UI thread only.
namespace D2RAccess::WayIn {
void Register(const D2RL::PluginContext* context);
void Reset();
// A look at the player's place, a few times a second in play; `world` is read afresh.
void Note(const Play::Lifecycle& state, const CollisionWorld::World& world, uint64_t now);

struct Back {
	EntityModel::Entity target; // always a place to walk to, though nothing was found there
	const char* how = "";       // which of the ways it is, for the log
};
// Where a retreat goes from here; nothing when this level was not looked at yet.
std::optional<Back> Find(const Play::Lifecycle& state);
}
