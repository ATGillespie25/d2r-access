#pragma once

#include "native_rooms.h"
#include "collision_world.h"
#include <vector>

// Limits navigation to logical rooms the player has physically entered.
namespace D2RAccess::NavigationPolicy {
bool Contains(const std::vector<NativeRooms::Room>& visited, CollisionWorld::Position position);
CollisionWorld::World Restrict(const CollisionWorld::World& world, const std::vector<NativeRooms::Room>& visited);
// Exploration's known ground: `visited`, `charted` (null when the automap cannot
// be read) and the room of `rooms` holding `player`, each room once.
std::vector<NativeRooms::Room> Explored(std::vector<NativeRooms::Room> visited,
	const std::vector<NativeRooms::Room>* charted, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player);
}
