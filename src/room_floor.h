#pragma once

#include "collision_world.h"
#include "explored_rooms.h"
#include "native_rooms.h"

// Whether a room has any floor at all: a level's edge can have whole rooms that are nothing but cliff or wall.
// Pure logic, unit-tested without the game.
namespace D2RAccess::RoomFloor {
// None only when the whole room is loaded and every cell of it is ground nobody can ever stand on. A shut door, a chest or a
// barrel can give way, so a cell with one counts as floor. So does the far bank of a river: no way is known to it, but there may
// be one. Unknown for a room not loaded whole, and for a world with ground masked out of it.
ExploredRooms::Floor Of(const CollisionWorld::World& world, const NativeRooms::Bounds& room);
}
