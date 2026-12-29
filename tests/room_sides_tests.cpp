#include "room_sides.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess;
using CollisionWorld::Position;

namespace {
const Strings::Table& English = Strings::For(Strings::Language::enUS);

// The map's sides: the room's own walls, each said as the one arrow that walks to it.
void MapSides() {
	// A room from 80,80 to 119,119 with a passage in each wall.
	const std::vector<Rooms::Opening> openings{
		{{110, 80}, 3, {110, 79}},  // top wall, world -Y
		{{119, 85}, 3, {120, 85}},  // right wall, +X
		{{90, 119}, 3, {90, 120}},  // bottom wall, +Y
		{{80, 112}, 3, {79, 112}}}; // left wall, -X
	const auto side = RoomSides::MapSide({3, -10});
	Check(side.x == 0 && side.y == -1, "an offset names the one world axis it points to most");
	Check(RoomSides::Wall(openings[0]).y == -1 && RoomSides::Wall(openings[1]).x == 1
		&& RoomSides::Wall(openings[2]).y == 1 && RoomSides::Wall(openings[3]).x == -1, "a passage names its own wall");
	const auto walls = [&openings] {
		std::string said;
		for (const auto& opening : openings) said += std::string(SpokenDirection::Of(RoomSides::Wall(opening), English)) + ";";
		return said;
	};
	Check(walls() == "up;right;down;left;", "a square room's four walls are the four arrows");
	SpokenDirection::SetStyle(SpokenDirection::Style::Compass);
	Check(walls() == "north;east;south;west;", "or the four compass points");
	SpokenDirection::SetStyle(SpokenDirection::Style::Clock);
	Check(walls() == "12 o'clock;3 o'clock;6 o'clock;9 o'clock;", "or the quarter hours");
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
}
}

int main() {
	MapSides();
	Passed();
}
