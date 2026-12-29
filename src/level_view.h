#pragma once

#include "level_route.h"
#include "native_rooms.h"
#include "collision_world.h"

#include <cstdint>
#include <vector>

// The level as a walk may know it: a copy of its map, and the world just read, both without the rooms
// that are not known ground (known_ground.h). The two go together by a stamp, CollisionWorld::World::view, so
// whoever is given such a world plans on its copy, and nothing learns from it.
// Pure logic, unit-tested without the game.
namespace D2RAccess::LevelRoute {

// The view follows what the walk itself sees of the level this often; policy. A copy is up to a
// million cells, and what is learnt while walking is mostly ground beside the way.
inline constexpr uint64_t ViewRefreshMs = 1000;

// Makes every cell of `world` inside `rooms` one no way crosses. Cells outside them are left as read,
// a neighbouring level's too: the crossings between areas are found on those.
void Mask(CollisionWorld::World& world, const std::vector<NativeRooms::Room>& rooms);

class View {
public:
	struct Limits {
		std::vector<NativeRooms::Room> unknown;
		Ground as = Ground::Hidden; // what the copy has there: Hidden, or Unseen for a walk that may head into it
		bool begins = false;        // a walk begins: it plans on everything learnt so far
		std::vector<NativeRooms::Room> unseen; // out of the world as well, and Unseen in the copy whatever `as` is
	};
	// Masks `world` and stamps it with the copy of `raw` it goes with, taken again when it has to be.
	// `raw` must have learnt from `world` already.
	void Limit(const Memory& raw, CollisionWorld::World& world, const Limits& limits, uint64_t now);
	// The copy a stamped world goes with; null for a world not stamped, and when the copy is gone.
	const Memory* Of(const CollisionWorld::World& world) const;
	// Whether that copy hides a room, so that no way crosses it.
	bool Hides(uint64_t room) const;
	// What a walk was just refused has to reach it without waiting.
	void Expire() { stale_ = true; }
	void Clear();
private:
	struct Key {
		uint64_t session = 0;
		int level = 0;
		Ground as = Ground::Hidden;
		std::vector<uint64_t> unknown, unseen; // sorted
		bool operator==(const Key&) const = default;
	};
	// Counted apart from the maps' own revisions, by which Plan and Reach tell maps apart, and never
	// started again: a world stamped before Clear goes with no later copy.
	uint64_t id_ = uint64_t{1} << 63;
	Key key_;
	Memory copy_;
	uint64_t raw_ = 0, taken_ = 0; // the revision copied, and when
	bool held_ = false, stale_ = false;
};
}
