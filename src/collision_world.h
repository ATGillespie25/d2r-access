#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>
#include <span>
#include <vector>

namespace D2RAccess::CollisionWorld {
struct Position { double x = 0, y = 0; };
// What a cell is to the body; Unknown where the game has no ground loaded.
enum class State { Unknown, Open, Blocked };
// D2 collision bits, corroborated by the native reader (docs/collision-semantics.md).
namespace Collision { inline constexpr uint16_t Wall = 0x0001, Blank = 0x0020, Object = 0x0400, Door = 0x0800; }
// Eight screen sectors clockwise from the top of the screen for a
// world offset, through the same projection at its 2:1 ratio; 0 when zero.
inline constexpr int ScreenSectors = 8;
// A world offset on the screen (x right, y down), at the projection's 2:1 ratio.
inline Position ScreenOffset(Position offset) { return {2 * (offset.x - offset.y), offset.x + offset.y}; }
inline int ScreenSector(Position offset) {
	const auto [x, y] = ScreenOffset(offset);
	const auto sector = std::lround(std::atan2(x, -y) / (2 * std::numbers::pi / ScreenSectors));
	return static_cast<int>((sector + ScreenSectors) % ScreenSectors);
}
enum class Layer { Movement, Terrain };

// A way out of the level: warp, stairs, portal or border crossing, and the level it leads to (0 when unknown).
struct LevelExit { Position position; uint32_t level = 0; };
struct RoomGrid {
	int x = 0, y = 0, width = 0, height = 0;
	std::vector<uint16_t> cells;
	// The player's room or one on its near list (RoomNear): the only rooms the game finds a Teleport's
	// target in (DUNGEON_GetRoomAtPosition, docs/teleport.md). True where no live read says otherwise.
	bool nearPlayer = true;
};
// Whether the cell `dx`,`dy` off the body's centre is part of the body, as the
// game's footprint dispatch (0x364C70 / 0x366D40) has it: pattern 0 is a point,
// 1/3/5 a five-cell cross, 2/4 a 3x3 square. The centre is not counted.
inline bool InBody(int bodyPattern, int dx, int dy) {
	return (dx || dy) && bodyPattern != 0 && std::abs(dx) <= 1 && std::abs(dy) <= 1
		&& (bodyPattern % 2 == 0 || dx == 0 || dy == 0);
}
struct World {
	Position player;
	Position subtileFraction; // native 16.16 low words, for motion only; collision uses player cells
	uint64_t session = 0;
	int level = 0, bodyPattern = 0;
	uint16_t walkingMask = 0;
	// Not 0: ground the player has not explored is masked out of `rooms`, and this is the view of the
	// level's map that goes with it (level_view.h). Such a world is never learnt from.
	uint64_t view = 0;
	std::vector<RoomGrid> rooms;
	int RoomAt(int x, int y) const; // index into rooms, or -1
	State Cell(int x, int y, Layer layer = Layer::Movement, uint16_t* flags = nullptr) const;
	State Body(int x, int y, Layer layer = Layer::Movement, uint16_t* flags = nullptr) const;
};
uint16_t TerrainCollisionFlags(uint16_t flags);
// A presence marker (NO_PATH 0x1000) no unit stands on any more, in a world
// the player's own stamp is already taken out of (NativeWorld). The game stamps
// a player as 0x80 on a five-cell cross with the marker at its centre, and a
// stamp can be left behind when the player moves on: 2026-09-29 two beside the
// player, with a shrine on the third side, refused every first step; 2026-09-30
// three more, each a cell ahead of the player with an arm or two already gone
// (the remover of a stamp beside it clears 0x80 on every cell of its own cross),
// and one marker with nothing left round it at all. They came of our own orders, which were made from the place the
// character is shown on, and so stamped that one too, until held_place.h. Neither the game nor the
// routes here cross a marker, so one in a doorway shuts the doorway.
//
// Two kinds are found: a player stamp's centre (0x80 with the marker, no
// monster or missile on the cell), whatever is left of its arms, and a bare
// marker (no player, monster or pet bit, and not on a corpse: the game keeps
// refusing that one). One within a cell of a unit in
// `units` is that unit's own and is left alone: a live stamp can sit a cell off
// where its unit is drawn. The player's own cell is never listed; the eight
// cells round it only when `beside` is set, which is for a player the game has
// refused to move: there a stamp is in the way whoever's it is.
struct LeftMarker { int x = 0, y = 0; uint16_t flags = 0; };
std::vector<LeftMarker> LeftMarkers(const World& world, std::span<const Position> units, bool beside);
// What to take off the game's map for one of them: the marker and the player
// bit at its centre, and the player bit on each arm that carries nothing else
// of a stamp and is no part of the player's own cross.
struct MarkerCell { int x = 0, y = 0; uint16_t mask = 0; };
std::vector<MarkerCell> MarkerCells(const World& world, const LeftMarker& marker);
}
