#include "explored_rooms.h"
#include "level_exit_layout.h"
#include "spoken_direction.h"
#include "terrain_overview.h"
#include "test_support.h"

#include <initializer_list>
#include <string>
#include <utility>

using namespace D2RAccess;
using CollisionWorld::Position;
using TerrainOverview::Layout;
using TerrainOverview::Summary;

namespace {
const Strings::Table& English = Strings::For(Strings::Language::enUS);
const Strings::Table& Spanish = Strings::For(Strings::Language::esES);
const EntityModel::Settings Scan{};
constexpr int Tile = LevelExitLayout::SubtilesPerTile;
constexpr int RoomTiles = 4, Origin = 100, Rooms = 3;

// Nine rooms of four tiles each, so the level spans twelve tiles per side;
// only the rooms listed as explored have ever been streamed.
Layout Level(std::initializer_list<std::pair<int, int>> explored) {
	Layout layout;
	for (int row = 0; row < Rooms; ++row)
		for (int column = 0; column < Rooms; ++column) {
			const int x = Origin + column * RoomTiles, y = Origin + row * RoomTiles;
			bool walked = false;
			for (const auto& room : explored) walked = walked || (room.first == x && room.second == y);
			layout.rooms.push_back({{x, y, RoomTiles, RoomTiles}, walked});
		}
	return layout;
}
// The subtile position of a tile's middle.
Position At(int tileX, int tileY) {
	return {static_cast<double>(tileX * Tile + Tile / 2), static_cast<double>(tileY * Tile + Tile / 2)};
}
std::string Place(const Layout& layout, Position player) {
	const std::string said = TerrainOverview::Speak(TerrainOverview::Describe(layout, player), "X", Scan, English);
	return said.substr(3, said.find(", 0 percent") - 3);
}

void Extent() {
	const auto layout = Level({});
	const auto box = TerrainOverview::Bounds(layout.rooms);
	Check(box.x == Origin && box.y == Origin && box.width == Rooms * RoomTiles && box.height == Rooms * RoomTiles,
		"the level's extent is the union of its rooms");
	Check(TerrainOverview::Bounds({}).width == 0, "a level with no rooms has no extent");
	Check(!TerrainOverview::Describe(layout, At(Origin - 1, Origin - 1)).valid,
		"a player outside every room has no overview");
	Check(TerrainOverview::Describe(layout, At(Origin, Origin)).valid, "a player inside a room has one");
}

// Thirds along each world axis: the level's sides are the four arrows, its corners the pairs.
void Places() {
	const auto layout = Level({});
	constexpr int Last = Origin + Rooms * RoomTiles - 1;
	Check(Place(layout, At(Origin + 6, Origin + 6)) == "centre", "the middle of the level is the centre");
	Check(Place(layout, At(Origin, Origin)) == "corner, up left", "the world origin is the corner up left");
	Check(Place(layout, At(Last, Last)) == "corner, down right", "the far world corner is the one down right");
	Check(Place(layout, At(Last, Origin)) == "corner, up right", "growing X alone is the corner up right");
	Check(Place(layout, At(Origin, Last)) == "corner, down left", "growing Y alone is the corner down left");
	Check(Place(layout, At(Origin + 6, Origin)) == "edge, up", "the middle of the near Y side is the edge up");
	Check(Place(layout, At(Last, Origin + 6)) == "edge, right", "the middle of the far X side is the edge right");
	Check(Place(layout, At(Origin + 6, Last)) == "edge, down", "the middle of the far Y side is the edge down");
	Check(Place(layout, At(Origin, Origin + 6)) == "edge, left", "the middle of the near X side is the edge left");
	SpokenDirection::SetStyle(SpokenDirection::Style::Compass);
	Check(Place(layout, At(Origin + 6, Origin)) == "edge, north" && Place(layout, At(Last, Last)) == "corner, southeast",
		"the places follow the direction setting");
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
}

// One utterance: where the player stands, then each side of the level with how
// far it reaches and where the unwalked part starts, then the places found.
void Spoken() {
	auto layout = Level({{104, 104}, {100, 100}});
	layout.neighbours.push_back({{104, 112, RoomTiles, RoomTiles}, "Rogue Encampment"});
	const auto summary = TerrainOverview::Describe(layout, At(106, 106));
	Check(summary.valid && summary.place.x == 0 && summary.place.y == 0, "the fixture puts the player in the centre");
	const std::string text = TerrainOverview::Speak(summary, "Blood Moor", Scan, English);
	Check(text == "Blood Moor, centre, 22 percent explored. up: edge at 35 units, unexplored from 15 units."
		" right: edge at 30 units, unexplored from 10 units."
		" down: Rogue Encampment at 30 units, unexplored from 10 units."
		" left: edge at 35 units, unexplored from 15 units",
		"the overview names the level, the place, the share seen and each side");
	Check(summary.percent == 22, "two of nine rooms seen is 22 percent, rounded down");
	Check(TerrainOverview::Describe(Level({}), At(106, 106)).percent == 0, "nothing seen is 0 percent");
	Check(TerrainOverview::Speak(summary, "Blood Moor", Scan, Spanish)
		== "Blood Moor, centro, explorado 22 por ciento. arriba: borde a 35 unidades, sin explorar desde 15 unidades."
		" derecha: borde a 30 unidades, sin explorar desde 10 unidades."
		" abajo: Rogue Encampment a 30 unidades, sin explorar desde 10 unidades."
		" izquierda: borde a 35 unidades, sin explorar desde 15 unidades",
		"the wording comes from the speech table, not the logic");
	SpokenDirection::SetStyle(SpokenDirection::Style::Clock);
	Check(TerrainOverview::Speak(summary, "Blood Moor", Scan, Spanish).find(". a las 12: borde a 35 unidades, sin explorar desde 15 unidades. a las 3: borde")
		!= std::string::npos, "the clock style names the sides by their hours");
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
	const std::string found = TerrainOverview::Speak(summary, "Blood Moor", Scan, English,
		{{"Waypoint", {0, -20}}, {"Forgotten Tower", {10, 10}}, {"", {1, 1}}});
	Check(found.ends_with(" left: edge at 35 units, unexplored from 15 units. Forgotten Tower, down right, 14 units. Waypoint, up, 20 units"),
		"the places found follow the sides, nearest first, with the direction before the distance as in a jump; a nameless one is left out");
}

void Directions() {
	const auto layout = Level({{104, 104}, {100, 104}});
	const auto summary = TerrainOverview::Describe(layout, At(106, 106));
	const auto& ahead = summary.legs[static_cast<size_t>(TerrainOverview::Side::Left)];
	const auto& behind = summary.legs[static_cast<size_t>(TerrainOverview::Side::Right)];
	Check(ahead.exploredToEdge && !ahead.hasUnexplored, "walked rooms all the way out read as explored");
	Check(ahead.edge > behind.edge, "the level reaches further towards the world origin from here");
	Check(behind.hasUnexplored && !behind.exploredToEdge, "a room never streamed is unexplored terrain");
	Check(behind.border.empty(), "no neighbour level is named where none was generated");
	// Only the first unwalked room counts: what lies behind it is unknown too.
	const auto fresh = TerrainOverview::Describe(Level({}), At(106, 106));
	const auto& first = fresh.legs[static_cast<size_t>(TerrainOverview::Side::Left)];
	Check(first.hasUnexplored && first.unexplored < 10, "an unexplored stretch can start at the first step");
	Check(TerrainOverview::Speak(fresh, "Blood Moor", Scan, English).find("unexplored from") == std::string::npos,
		"a stretch unexplored from the player's feet is spoken without a distance");
	Check(TerrainOverview::Speak(fresh, "Blood Moor", Scan, English).find("unexplored") != std::string::npos,
		"but it is still spoken as unexplored");
}

// A generated level across the border is named, exactly as the exit review
// names it; an ungenerated one is simply the edge.
void Borders() {
	auto layout = Level({});
	layout.neighbours.push_back({{104, 112, RoomTiles, RoomTiles}, "Rogue Encampment"});
	const auto summary = TerrainOverview::Describe(layout, At(106, 106));
	Check(summary.legs[static_cast<size_t>(TerrainOverview::Side::Down)].border == "Rogue Encampment",
		"the level beyond the edge is named where the game has generated it");
	Check(summary.legs[static_cast<size_t>(TerrainOverview::Side::Up)].border.empty(),
		"the opposite edge names nothing");
	Check(TerrainOverview::Speak(summary, "Blood Moor", Scan, English).find("Rogue Encampment at 30 units")
		!= std::string::npos, "a named border replaces the plain edge");
	const std::string listed = TerrainOverview::Speak(summary, "Blood Moor", Scan, English,
		{{"Rogue Encampment", {0, 30}}, {"Den of Evil", {10, 0}}});
	Check(listed.find("Rogue Encampment") == listed.rfind("Rogue Encampment"), "a border found as a crossing is said once");
	Check(listed.find("Den of Evil") != std::string::npos, "other landmarks are still listed");
}

void Explored() {
	ExploredRooms::Memory memory;
	Check(memory.Mark(1, 10, 20), "a room is new the first time it is streamed");
	Check(!memory.Mark(1, 10, 20), "and known from then on");
	Check(memory.Explored(1, 10, 20) && !memory.Explored(1, 10, 21), "rooms are keyed by their tile origin");
	Check(!memory.Explored(2, 10, 20), "and by their level, so two levels never share a map");
	memory.Mark(2, 30, 40);
	Check(memory.Count(1) == 1 && memory.Count(2) == 1 && memory.Count(3) == 0, "each level counts its own rooms");
	memory.Forget();
	Check(!memory.Explored(1, 10, 20) && memory.Count(1) == 0, "a new session starts from an unexplored map");
}

}

// The share is drawn tiles over drawable tiles, rooms never streamed estimated by density.
void Tiles() {
	constexpr size_t RoomArea = RoomTiles * RoomTiles;
	// Entry state: three of nine rooms charted, a sliver of each drawn, the rest unmeasured.
	auto entry = Level({{100, 100}, {104, 100}, {108, 100}});
	for (size_t i = 0; i < entry.rooms.size(); ++i) {
		auto& room = entry.rooms[i];
		room.measured = i < 3;
		room.drawable = room.measured ? RoomArea : 0;
		room.drawn = room.measured ? 2 : 0;
	}
	const auto first = TerrainOverview::Describe(entry, At(Origin, Origin));
	Check(first.byTiles && first.drawableTiles == 9 * RoomArea && first.estimatedTiles == 6 * RoomArea && first.drawnTiles == 6,
		"unmeasured rooms are estimated at the measured rooms' density");
	Check(first.percent == 4, "a few drawn tiles of charted rooms read well under the room share (33 percent)");

	auto half = Level({});
	for (auto& room : half.rooms) { room.explored = true; room.measured = true; room.drawable = RoomArea; room.drawn = RoomArea / 2; }
	half.rooms.back().explored = false;
	Check(TerrainOverview::Describe(half, At(Origin, Origin)).percent == 50, "rooms mostly visited but half drawn read about half");
	half.rooms.back().frontier = false;
	Check(TerrainOverview::Describe(half, At(Origin, Origin)).percent == 100, "an unexplored room the scanner does not list leaves nothing to find");
	// 2026-12-30: "61 percent explored" where H said "No unexplored ground", for rooms behind the level's edge.
	half.rooms.back().frontier = half.rooms.back().shut = true;
	const auto walled = TerrainOverview::Describe(half, At(Origin, Origin));
	Check(walled.percent == 100, "nor does one with no way in");
	auto row = Level({{100, 100}, {104, 100}});
	row.rooms[2].shut = true;
	Check(TerrainOverview::Describe(row, At(Origin, Origin)).legs[static_cast<size_t>(TerrainOverview::Side::Right)].exploredToEdge,
		"on the side where such a room lies nothing is said to be unexplored");
	Check(TerrainOverview::Describe(row, At(Origin, Origin)).percent == 25, "and the share is of the rooms that can be explored");
	half.rooms.back().shut = false;
	half.rooms.back().explored = true;
	half.rooms.back().frontier = true;
	Check(TerrainOverview::Describe(half, At(Origin, Origin)).percent == 100, "every room explored is 100 percent even with half the tiles drawn");
	auto byRooms = Level({});
	for (auto& room : byRooms.rooms) room.explored = true;
	Check(TerrainOverview::Describe(byRooms, At(Origin, Origin)).percent == 100, "every room explored is 100 percent by rooms too");
	for (auto& room : byRooms.rooms) { room.explored = false; room.frontier = false; }
	Check(TerrainOverview::Describe(byRooms, At(Origin, Origin)).percent == 0, "a level not explored at all is not 100 for want of a frontier");

	auto sparse = half;
	for (auto& room : sparse.rooms) room.drawable = RoomArea / 2;
	sparse.rooms.back().measured = false;
	const auto estimated = TerrainOverview::Describe(sparse, At(Origin, Origin));
	Check(estimated.estimatedTiles == RoomArea / 2 && estimated.drawableTiles == 9 * RoomArea / 2,
		"the estimate follows the mean drawable density, not the room area");
	Check(TerrainOverview::Describe(Level({{100, 100}}), At(Origin, Origin)).percent == 11 && !TerrainOverview::Describe(Level({}), At(Origin, Origin)).byTiles,
		"with no measured room the room count is kept");

	// Charted in an earlier game (a tester, 2026-10-24: a full automap read 43 percent): what the
	// automap kept of a room not streamed again counts as drawn, and its estimate is never less.
	auto earlier = sparse;
	for (auto& room : earlier.rooms) room.drawn = RoomArea / 2;
	Check(TerrainOverview::Describe(earlier, At(Origin, Origin)).percent == 100, "a whole map is 100 percent with a room not streamed");
	earlier.rooms.back().drawn = RoomArea;
	const auto denser = TerrainOverview::Describe(earlier, At(Origin, Origin));
	Check(denser.percent == 100 && denser.estimatedTiles == RoomArea, "an estimate never falls below what is drawn");
}

int main() {
	EntityModel::SetYards(false); // the phrases below are in units and steps
	Tiles();
	Extent();
	Places();
	Spoken();
	Directions();
	Borders();
	Explored();
	Passed();
	return 0;
}
