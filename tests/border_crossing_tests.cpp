#include "border_crossing.h"
#include "crossing_memory.h"
#include "level_memory.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_level_exits.h"
#include "native_rooms.h"
#include "native_world.h"
#include "zone_transitions.h"
#include "test_support.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

using namespace D2RAccess;
namespace {
// Fixture rooms are measured in subtiles: two side by side.
const std::vector<NativeRooms::Room> levelRooms{{0, 0, 50, 50, 1}, {50, 0, 50, 50, 2}};
std::vector<NativeLevelAreas::Area> actAreas; // the act's built areas; none when unreadable
std::vector<CollisionWorld::Position> cutOffAt;        // what the walks' map shows cut off
std::optional<CollisionWorld::Position> loadedCrossing; // the crossing on the loaded floor
}

namespace D2RAccess::LevelMemory {
const RoomGraph::Graph* Rooms(const Lifecycle&) {
	static const auto graph = RoomGraph::Build(levelRooms);
	return &graph;
}
std::vector<bool> CutOff(const CollisionWorld::World&, const std::vector<const EntityModel::Entity*>& things) {
	std::vector<bool> cut;
	for (const auto* thing : things)
		cut.push_back(std::any_of(cutOffAt.begin(), cutOffAt.end(), [&](CollisionWorld::Position at) { return at.x == thing->position.x && at.y == thing->position.y; }));
	return cut;
}
}
namespace D2RAccess::NativeWorld { uintptr_t PlayerRoom() noexcept { return 0; } }
namespace D2RAccess::NativeRooms {
Bounds Subtiles(const Room& room) { return {room.tileX, room.tileY, room.tileX + room.tileWidth, room.tileY + room.tileHeight}; }
bool Contains(const Bounds& bounds, int x, int y) { return x >= bounds.minX && x < bounds.maxX && y >= bounds.minY && y < bounds.maxY; }
size_t Containing(const std::vector<Room>& rooms, CollisionWorld::Position subtile) {
	for (size_t i = 0; i < rooms.size(); ++i)
		if (Contains(Subtiles(rooms[i]), static_cast<int>(subtile.x), static_cast<int>(subtile.y))) return i;
	return None;
}
}
namespace D2RAccess::NativeLevelAreas {
bool Read(uintptr_t, std::vector<Area>& output) { output = actAreas; return !actAreas.empty(); }
}
namespace D2RAccess::NativeEntities { bool ReadLayout(uint32_t, bool, NativeLevelExits::Layout&) { return true; } }
namespace D2RAccess::ZoneTransitions {
std::vector<CollisionWorld::LevelExit> Find(const CollisionWorld::World&, const NativeLevelExits::Layout&, double, const std::vector<CollisionWorld::LevelExit>&) {
	return loadedCrossing ? std::vector<CollisionWorld::LevelExit>{{*loadedCrossing, 51}} : std::vector<CollisionWorld::LevelExit>{};
}
bool Crosses(const EntityModel::Entity& entity) { return entity.destinationLevel != 0; }
bool MoveToCrossing(EntityModel::Entity& entity, const std::vector<CollisionWorld::LevelExit>& crossings) {
	if (crossings.empty()) return false;
	entity.position = crossings.front().position;
	return true;
}
}

int main() {
	CollisionWorld::World here;
	here.player = {10, 10};
	const auto border = [](uint32_t to) {
		EntityModel::Entity entity{.id = to, .kind = EntityModel::Kind::Exit, .position = {50, 0}, .name = "border"};
		entity.destinationLevel = to;
		return entity;
	};

	EntityModel::Entity chest{.id = 3, .kind = EntityModel::Kind::Object, .position = {30, 30}, .name = "chest"};
	Check(!BorderCrossing::Place(42, 1, 50, here, chest) && chest.position.x == 30, "what is no border stays where it is");

	// A border with three openings seen: a walk goes to the nearest that can be got to.
	CrossingMemory::Note(1, 50, {{{20, 10}, 51}, {{60, 10}, 51}, {{90, 10}, 51}});
	const auto opening = [&](std::vector<CollisionWorld::Position> cut) {
		cutOffAt = std::move(cut);
		auto entity = border(51);
		Check(!BorderCrossing::Place(42, 1, 50, here, entity), "a border with an opening is walked to there");
		return entity.position.x;
	};
	Check(opening({}) == 20, "the nearest opening is the one to cross by");
	Check(opening({{20, 10}}) == 60, "cut off, the next one is taken");
	Check(opening({{20, 10}, {60, 10}}) == 90, "and the last when it alone is left");
	Check(opening({{20, 10}, {60, 10}, {90, 10}}) == 20, "with all of them cut off it is the nearest again, to be refused");
	loadedCrossing = {15, 40};
	Check(opening({}) == 15, "the opening on the loaded floor comes before those seen");
	loadedCrossing.reset();

	// Lut Gholein, 2026-10-20: before its gate was seen, all of the edge shared with the Rocky Waste is the goal.
	actAreas = {{40, 0, 0, 20, 10}, {41, 20, 0, 20, 10}};
	auto waste = border(41);
	waste.position = {99, 25};
	const auto along = BorderCrossing::Place(42, 1, 40, here, waste);
	Check(along && along->maxY - along->minY >= 45 && along->minX > 90, "with no crossing known the whole shared edge is reached for");
	Check(waste.position.x == 99, "named by its middle meanwhile");
	auto outside = border(41);
	outside.position = {100, 25};
	Check(BorderCrossing::Place(42, 1, 40, here, outside) && outside.position.x == 99, "a middle that falls in the other area is brought back into this one");
	auto stairs = border(41);
	stairs.unit = 5;
	Check(!BorderCrossing::Place(42, 1, 40, here, stairs), "a stair is a thing in one place, with no edge to walk along");
	actAreas.clear();
	auto unread = border(41);
	Check(!BorderCrossing::Place(42, 1, 40, here, unread) && unread.position.x == 50, "with the act's areas unreadable the border stays as named");
	Passed();
}
