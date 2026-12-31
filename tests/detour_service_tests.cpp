#include "detour_service.h"
#include "level_memory.h"
#include "native_entities.h"
#include "test_support.h"

using namespace D2RAccess;

// The second half of a way through a neighbouring area: when it is looked for, and that the looking ends.
namespace {
constexpr int Home = 78, Beside = 76;
bool known = false; // the way back in has been loaded
CollisionWorld::World World(int level, size_t rooms) {
	CollisionWorld::World world;
	world.session = 1;
	world.level = level;
	world.rooms.resize(rooms);
	return world;
}
void Choose() {
	EntityModel::Entity room;
	room.kind = EntityModel::Kind::Room;
	room.category = EntityModel::Category::UnexploredRoom;
	room.placeId = 179;
	room.name = "Unexplored area 179";
	const auto ways = DetourService::Find(World(Home, 9), {room}, false);
	Check(ways.size() == 1, "one way round");
	DetourService::Chosen(ways[0]);
}
}
namespace D2RAccess::LevelMemory {
std::vector<std::optional<RoomDetour>> Detours(const CollisionWorld::World&, const std::vector<const EntityModel::Entity*>& things, bool) {
	return std::vector<std::optional<RoomDetour>>(things.size(), RoomDetour{Beside, {10, 10}, 5, {}});
}
std::optional<RoomDetour> DetourBack(const CollisionWorld::World&, int level, const NativeRooms::Bounds& room) {
	return known ? std::optional(RoomDetour{level, {40, 40}, 9, room}) : std::nullopt;
}
std::vector<bool> CutOff(const CollisionWorld::World&, const std::vector<const EntityModel::Entity*>& things) { return std::vector<bool>(things.size(), true); }
}
namespace D2RAccess::NativeEntities { std::string LevelName(uint32_t) { return "Flayer Jungle"; } }

int main() {
	Check(!DetourService::Due(1, Home), "nothing chosen, nothing due");
	Choose();
	Check(DetourService::Due(1, Beside), "across the border the way on is due at once");
	Check(DetourService::Look(World(Beside, 2)) && !DetourService::Onward(World(Beside, 2)), "a look before the way is loaded finds none");
	Check(!DetourService::Look(World(Beside, 2)) && DetourService::Due(1, Beside), "it is not looked for again in the same ground");
	known = true;
	Check(DetourService::Look(World(Beside, 5)) && DetourService::Onward(World(Beside, 5)), "but as soon as more has loaded");
	DetourService::Found();
	Check(!DetourService::Due(1, Beside), "once found it is told once");

	// It is never found: the looks end with the loading, and the choice with the areas it was about.
	known = false;
	(void)DetourService::Due(1, Home);
	Check(DetourService::Due(1, Beside), "come into again it is due again");
	int looks = 0;
	for (int update = 0; update < 1000; ++update) looks += DetourService::Look(World(Beside, update < 9 ? update : 9));
	Check(looks == 9, "a way that is not there is not looked for all the time");
	Check(!DetourService::Due(1, 1) && !DetourService::Due(1, Beside), "a third area ends it");
	Choose();
	Check(!DetourService::Due(2, Beside), "and so does another game");
	Passed();
}
