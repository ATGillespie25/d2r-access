#pragma once

#include "entity_radar.h"
#include "level_route.h"
#include "collision_world.h"

#include <cstdint>
#include <optional>

// Where the border between two areas is walked across: where both levels' floor meets, rarely at the middle
// of the shared edge that names it. UI thread only. docs/level-exits.md#area-borders
namespace D2RAccess::BorderCrossing {
// Moves `entity`, a border, to its crossing, loaded or seen this game: of several openings the nearest that
// `world` does not show cut off, if there is one. Gives the stretch of shared edge to reach while no crossing
// is known, else nothing.
std::optional<LevelRoute::Area> Place(uint32_t player, uint64_t session, int level, const CollisionWorld::World& world,
	EntityRadar::Entity& entity);
}
