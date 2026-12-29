#pragma once

#include "entity_model.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>
#include <cstdint>
#include <vector>

// Remembers where the player's corpses lie in this game, and gives the level
// scanner the way back: the place itself on its level, else the known exit (or
// waypoint) toward it. UI thread, but for NoteDeath. `docs/death-place.md`
namespace D2RAccess::DeathPlaceService {

void Register(const D2RL::PluginContext* context);
// The death screen opened. Any thread.
void NoteDeath();
void Unregister();
// Called with every fresh world read: records a pending death at the last place
// the player stood. `corpses` are the ids the roster lists for the player, null
// when they could not be read.
void Track(uint64_t session, uint32_t seed, int level, CollisionWorld::Position player, const std::vector<uint32_t>* corpses);
// The scanner's entries for the map `seed`, in the corpse category.
// `here` is the current level's catalogue, whose exits and waypoint are used.
std::vector<EntityModel::Entity> Landmarks(uint32_t seed, int level, CollisionWorld::Position player,
	const std::vector<EntityModel::Entity>& here);

}
