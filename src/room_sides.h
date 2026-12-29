#pragma once

#include "rooms.h"

// The map's sides a dungeon room's ways out are told by: the room's own walls, which run
// along the world axes and so are the four single arrows (direction_frame.h): world -Y is
// the wall up, +X right, +Y down, -X left. Engine-free.
// `docs/rooms.md`
namespace D2RAccess::RoomSides {
using CollisionWorld::Position;

// A world offset as the map's side it points to most: one of the four world axes.
Position MapSide(Position offset);
// The wall a passage is in, outward: a world axis.
Position Wall(const Rooms::Opening& opening);
}
