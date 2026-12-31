#include "room_floor.h"

#include <algorithm>

namespace D2RAccess::RoomFloor {
using ExploredRooms::Floor;
namespace { constexpr uint16_t NoPath = 0x1000; } // the presence marker (CollisionWorld::TerrainCollisionFlags)

Floor Of(const CollisionWorld::World& world, const NativeRooms::Bounds& room) {
	using namespace CollisionWorld::Collision;
	// What stops a walk for good. The marker of somebody standing there is none of it, nor is what can be opened or broken.
	const auto closed = static_cast<uint16_t>(world.walkingMask & ~(NoPath | Door | Object));
	if (world.view || !closed) return Floor::Unknown;
	const int width = room.maxX - room.minX, height = room.maxY - room.minY;
	const auto grid = std::ranges::find_if(world.rooms, [&](const auto& loaded) {
		return loaded.x == room.minX && loaded.y == room.minY && loaded.width == width && loaded.height == height; });
	if (width <= 0 || height <= 0 || grid == world.rooms.end() || grid->cells.size() != static_cast<size_t>(width) * height) return Floor::Unknown;
	return std::ranges::all_of(grid->cells, [closed](uint16_t cell) {
		return (cell & Blank) || (CollisionWorld::TerrainCollisionFlags(cell) & closed); }) ? Floor::None : Floor::Some;
}
}
