#include "standing_units.h"
#include "test_support.h"

using namespace D2RAccess;
using StandingUnits::LingerMs;
using StandingUnits::StandMs;

// Who stands still on the floor, told from who walks by looks alone.
namespace {
constexpr uint16_t Monster = 0x1100, Player = 0x1080, Pet = 0x2100;
CollisionWorld::World Floor(int level = 1) {
	CollisionWorld::World world;
	world.session = 1;
	world.level = level;
	world.walkingMask = 0x1C09;
	world.rooms.push_back({100, 200, 40, 40, std::vector<uint16_t>(1600, 0)});
	world.rooms.push_back({140, 200, 40, 40, std::vector<uint16_t>(1600, 0)});
	return world;
}
void Put(CollisionWorld::World& world, int x, int y, uint16_t flags) {
	auto& room = world.rooms[static_cast<size_t>(world.RoomAt(x, y))];
	room.cells[static_cast<size_t>(y - room.y) * room.width + (x - room.x)] = flags;
}
CollisionWorld::World With(int x, int y, uint16_t flags) {
	auto world = Floor();
	Put(world, x, y, flags);
	return world;
}

void WhoCounts() {
	auto world = Floor();
	Put(world, 110, 210, Monster);
	Put(world, 150, 210, Player);
	Put(world, 112, 210, Pet);
	Put(world, 114, 210, 0x0100); // an arm of a stamp, which the body may stand on
	Put(world, 116, 210, 0x1101); // on a wall: the terrain shuts it
	Put(world, 118, 210, 0x1000); // a bare marker: shut on the terrain layer already
	Put(world, 120, 210, 0x1020); // no ground
	const auto markers = StandingUnits::Read(world);
	Check(markers.size() == 2 && markers[0].x == 110 && markers[0].y == 210 && markers[0].Monster() && markers[1].x == 150 && !markers[1].Monster(),
		"those that shut open ground, a pet not among them");
	// The room listed first owns a cell two cover.
	world = With(110, 210, Monster);
	world.rooms.insert(world.rooms.begin(), {100, 200, 40, 40, std::vector<uint16_t>(1600, 0)});
	Check(StandingUnits::Read(world).empty(), "another room's copy of a cell is not read");
}

void WhoStands() {
	StandingUnits::Watch watch;
	watch.Note(With(110, 210, Monster), 1000);
	Check(watch.Standing().empty(), "one look tells nothing");
	watch.Note(With(110, 210, Monster), 1000 + StandMs - 1);
	Check(watch.Standing().empty(), "nor does a short while");
	watch.Note(With(110, 210, Monster), 1000 + StandMs);
	Check(watch.Standing().size() == 1 && watch.Standing()[0].StoodMs() == StandMs, "then it stands");
	watch.Note(With(111, 210, Monster), 1600);
	Check(watch.Standing().size() == 1 && watch.Standing()[0].x == 110 && watch.Standing(0).empty(), "gone, it is taken to be there for a moment, but not in a chase");
	watch.Note(With(110, 210, Monster), 1800);
	Check(watch.Standing(0).size() == 1 && watch.Standing(0)[0].since == 1000, "back again, it stands as before");
	watch.Note(Floor(), 1800 + LingerMs);
	Check(watch.Standing().empty(), "and it is forgotten");
	for (int step = 0; step < 20; ++step) watch.Note(With(110 + step, 210, Monster), 4000 + step * 200ull);
	Check(watch.Standing().empty(), "one that walks never stands");
}

void Elsewhere() {
	StandingUnits::Watch watch;
	watch.Note(With(110, 210, Monster), 1000);
	watch.Note(With(110, 210, Monster), 2000);
	Check(watch.Standing().size() == 1, "fixture: one stands");
	watch.Note(Floor(2), 2100);
	Check(watch.Standing().empty(), "nobody of the level before");
	watch.Note(With(110, 210, Monster), 3000);
	Check(watch.Standing().empty(), "and back there, they are looked at afresh");
	watch.Note(With(110, 210, Monster), 4000);
	watch.Note(With(110, 210, Monster), 10);
	Check(watch.Standing().empty(), "a clock set back starts it over");
}
}

int main() {
	WhoCounts();
	WhoStands();
	Elsewhere();
	Passed();
}
