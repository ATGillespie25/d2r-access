#pragma once
#include "entity_radar.h"
#include "native_entities_reads.h"
#include <cstdint>

// The world's objects: chests, doors, shrines, portals, waypoints, pads and what a quest needs used.
namespace D2RAccess::NativeEntities {
// False for what the game itself would not let the player target in the object's present mode.
bool ReadObject(uintptr_t unit, uintptr_t room, const Tables& tables, uint64_t session, EntityRadar::Entity& entity);
}
