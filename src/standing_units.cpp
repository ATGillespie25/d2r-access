#include "standing_units.h"

#include <algorithm>

namespace D2RAccess::StandingUnits {
std::vector<Marker> Read(const CollisionWorld::World& world) {
	std::vector<Marker> markers;
	for (size_t index = 0; index < world.rooms.size(); ++index) {
		const auto& room = world.rooms[index];
		const size_t count = std::min(room.cells.size(), static_cast<size_t>(room.width) * static_cast<size_t>(room.height));
		for (size_t cell = 0; cell < count; ++cell) {
			const uint16_t flags = room.cells[cell];
			// Shut to a walker, and open as soon as whoever is there is not.
			if (!(flags & world.walkingMask) || (flags & CollisionWorld::Collision::Blank) || (CollisionWorld::TerrainCollisionFlags(flags) & world.walkingMask)) continue;
			const int x = room.x + static_cast<int>(cell % static_cast<size_t>(room.width));
			const int y = room.y + static_cast<int>(cell / static_cast<size_t>(room.width));
			if (world.RoomAt(x, y) == static_cast<int>(index)) markers.push_back({x, y, flags});
		}
	}
	return markers;
}

void Watch::Note(const CollisionWorld::World& world, uint64_t now) {
	if (world.session != session_ || world.level != level_ || now < last_) Clear();
	session_ = world.session;
	level_ = world.level;
	last_ = now;
	std::vector<Marker> next = Read(world);
	for (auto& marker : next) {
		marker.since = marker.seen = now;
		const auto known = std::ranges::find_if(markers_, [&](const Marker& other) { return other.x == marker.x && other.y == marker.y; });
		if (known != markers_.end()) marker.since = known->since;
	}
	for (const auto& known : markers_) {
		if (known.seen == now || known.StoodMs() < StandMs || now - known.seen >= LingerMs) continue;
		if (std::ranges::none_of(next, [&](const Marker& marker) { return marker.x == known.x && marker.y == known.y; })) next.push_back(known);
	}
	markers_ = std::move(next);
}

std::vector<Marker> Watch::Standing(uint64_t linger) const {
	std::vector<Marker> standing;
	for (const auto& marker : markers_) if (marker.StoodMs() >= StandMs && last_ - marker.seen <= linger) standing.push_back(marker);
	return standing;
}
}
