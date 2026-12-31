#pragma once

#include "entity_model.h"
#include "collision_world.h"

#include <cstdint>
#include <optional>
#include <vector>

// Unexplored rooms cut off on foot in their own level but got to by way of a
// neighbouring one, in two legs: to the crossing out, then, once across, to the
// crossing back in. docs/detours.md
namespace D2RAccess::DetourService {
// The rooms of `cut` (scanner room entries) with a way through a neighbour, each as the crossing to
// leave by, nearest first by the whole way. `mostlyUnseen`: most of the level was never shown, so ground of
// the neighbour not shown yet may be a way when none is known.
std::vector<EntityModel::Entity> Find(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& cut, bool mostlyUnseen);
bool IsDetour(const EntityModel::Entity& entity);
// The player chose one of the entries Find gave last: its second leg is kept for the other side.
void Chosen(const EntityModel::Entity& entity);
// In the level passed through: the crossing back in, on the way to the room chosen.
std::optional<EntityModel::Entity> Onward(const CollisionWorld::World& world);
// Whether a level was come into with a room chosen, and the way on is not found yet. Forgets the choice
// when the game or the levels are others. Cheap: called every update.
bool Due(uint64_t session, int level);
// One look for the way on. False where there is nothing new to look at: the level loads room by room, and each look is
// at more of it than any before.
bool Look(const CollisionWorld::World& world);
void Found();
// Forgets the choice once its room is got to on foot from where `world` has the player.
void ForgetReached(const CollisionWorld::World& world);
}
