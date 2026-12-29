#pragma once
#include "entity_model.h"
#include "native_entities_reads.h"
#include <cstdint>
#include <vector>

// The ways out of a level: a loaded warp, the stairs an opened object leads down, and those known only from the
// level's presets or from the areas around it.
namespace D2RAccess::NativeEntities {
// A level exit: the warp unit's node in its room, named after the destination level
// the way the game's hover label does. Walk-through warps the game marks NoInteract
// are skipped: their click proxy is an OpenWarp object (native_entities_objects.h).
bool ReadWarp(uintptr_t unit, uintptr_t room, const Tables& tables, EntityModel::Entity& entity);
// The walk-through warp an opened stair or door leads on through: in its own room, else in a
// room beside it, as Travincal's door to the Durance of Hate may be (a tester, 2026-10-27).
uint32_t OpenedWarpDestination(uintptr_t room);
// Once per opened stair or trapdoor; to=0 when neither its room nor one beside it holds a linked walk-through warp.
void LogUnfolded(const EntityModel::Entity& entity, uint32_t classId);
// Permanent level transitions may outlive their loaded warp units. Read
// the existing presets across this level, then merge by exact position.
void AddDistantExits(uintptr_t room, const Tables& tables, std::vector<EntityModel::Entity>& entities);
// The other half of "which way out", and the only half a town has: the
// areas of the act that touch this one. Nothing joins them but the map, so
// there is no warp to find -- see native_level_areas.h.
// Its own opt-in, not distantExits: a boundary is level-wide, so it is for
// the catalogue and not for the scan that answers what is nearby.
// The level id is the identity, so the same boundary is one landmark
// however the player moves along it.
void AddLevelBearings(uintptr_t room, const Tables& tables, std::vector<EntityModel::Entity>& entities);
}
