#include "native_entities.h"

#include "entity_layout.h"
#include "ground_item_layout.h"
#include "native_entities_monsters.h"
#include "native_entities_reads.h"
#include "native_entities_support.h"
#include "native_ground_items.h"
#include "native_memory.h"

#include <array>
#include <unordered_set>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitType, GroundItemLayout::UnitId, GroundItemLayout::UnitPath, GroundItemLayout::UnitNext;
using GroundItemLayout::RoomNeighbors, GroundItemLayout::RoomNeighborCount, GroundItemLayout::RoomFirstUnit;
using GroundItemLayout::MaxRooms, GroundItemLayout::MaxUnits;
using NativeMemory::Peek;

// Spreads an id over all the bits, so that the sum over a set of them stands for the set, whatever its order (splitmix64).
uint64_t Spread(uint64_t id) {
	id += 0x9E3779B97F4A7C15ULL;
	id = (id ^ (id >> 30)) * 0xBF58476D1CE4E5B9ULL;
	id = (id ^ (id >> 27)) * 0x94D049BB133111EBULL;
	return id ^ (id >> 31);
}
}

Glance GlancePlayer(uintptr_t player, uint32_t playerId, uint8_t thingType, uint32_t thingId) {
	const NativeMemory::ReadScope scope;
	uint32_t type = 0, id = 0, count = 0;
	uintptr_t path = 0, room = 0, neighbours = 0;
	std::array<uintptr_t, MaxRooms + 1> rooms{};
	if (!player || !Peek(player + UnitType, type) || type != GroundItemLayout::PlayerType || !Peek(player + UnitId, id) || id != playerId
		|| !Peek(player + UnitPath, path) || !path || !Peek(path + PathRoom, room) || !room
		|| !Peek(room + RoomNeighbors, neighbours) || !Peek(room + RoomNeighborCount, count) || count > MaxRooms
		|| (count && !NativeMemory::Copy(neighbours, rooms.data() + 1, count * sizeof(uintptr_t)))) return {};
	rooms[0] = room;
	Glance glance{.read = true};
	size_t units = 0;
	for (size_t i = 0; i <= count; ++i) {
		uintptr_t unit = 0;
		// Its own room stands among a room's neighbours too.
		if (!rooms[i] || (i && rooms[i] == room) || !Peek(rooms[i] + RoomFirstUnit, unit)) continue;
		for (; unit && units < MaxUnits; ++units) {
			if (!Peek(unit + UnitType, type) || !Peek(unit + UnitId, id)) break;
			if (type == MonsterType && !DeadMonster(unit)) glance.living += Spread(id);
			if (type == thingType && id == thingId && !(type == MonsterType && DeadMonster(unit))) {
				CollisionWorld::Position at;
				if (DynamicPosition(unit, rooms[i], at) || StaticPosition(unit, rooms[i], at)) glance.thing = at;
			}
			if (!Peek(unit + UnitNext, unit)) break;
		}
	}
	return glance;
}

Glance GlanceRound(uint32_t playerId, uint8_t thingType, uint32_t thingId) {
	uintptr_t player = 0, tables = 0;
	if (!Verified().base || !NativeGroundItems::RuntimeRoots(player, tables)) return {};
	return GlancePlayer(player, playerId, thingType, thingId);
}
}
