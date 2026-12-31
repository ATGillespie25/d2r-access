#pragma once

#include "entity_model.h"
#include "native_level_exits.h"
#include "direction_frame.h"
#include "speech_strings.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

// The automap read aloud: where in the level the player stands, how far the
// terrain reaches towards each side of the level, where the part they have not
// walked yet begins, and the places already found. Named neighbouring levels
// only, never a route. Engine-free, so it is unit-tested without the game.
// `docs/terrain-overview.md`
namespace D2RAccess::TerrainOverview {
using NativeLevelExits::TileRect;
using CollisionWorld::Position;

// `drawable`: the tiles the automap can draw, once the room has been streamed (`measured`);
// `drawn`: those it has drawn, or any drawn in an unmeasured room. `frontier`: touches an
// explored room, so the scanner lists it while unexplored. `shut`: unexplored, and the map shows no way in: nothing there is
// left to explore, and the scanner doesn't list it.
struct Room { TileRect rect; bool explored = false; bool measured = false; size_t drawable = 0, drawn = 0; bool frontier = true; bool shut = false; };
// A room of another level that the game has already generated, so naming it
// gives nothing away, exactly as the exit review does.
struct Neighbour { TileRect rect; std::string name; };
struct Layout { std::vector<Room> rooms; std::vector<Neighbour> neighbours; };

// The level's rectangle lies along the world axes, as the arrows do.
enum class Side { Up, Right, Down, Left };
inline constexpr size_t SideCount = 4;
// The world step towards each side.
inline constexpr std::array<Position, SideCount> SideSteps{DirectionFrame::Up, DirectionFrame::Right, DirectionFrame::Down, DirectionFrame::Left};

// What one side looks like from where the player stands.
struct Leg {
	double edge = 0;           // subtiles to where the level stops
	double unexplored = 0;     // subtiles to the first room never streamed
	bool hasUnexplored = false;
	bool exploredToEdge = false; // walked terrain all the way to the edge
	std::string border;          // the level across the edge, when it is generated
};

// Where in the level the player stands: thirds along each world axis, so nine
// places: the centre, four edges and four corners, each named by its direction.
inline constexpr int ThirdsPerAxis = 3;

struct Summary {
	bool valid = false;
	Position place;    // from the level's centre, -1, 0 or 1 thirds along each world axis
	int percent = 0;   // share of the level's drawable tiles drawn on the automap; rooms explored when none is measured; 100 when the scanner lists no unexplored room
	size_t drawnTiles = 0, drawableTiles = 0, estimatedTiles = 0; // drawableTiles includes the estimate
	bool byTiles = false;
	TileRect box;      // the level's extent, the union of its rooms
	std::array<Leg, SideCount> legs{}; // Side order
};

// A place the scanner has already logged in this level, as the automap shows
// it: an exit, a waypoint, the stash, a quest object.
struct Landmark { std::string name; Position offset; }; // offset from the player, in subtiles

// The union of the rooms' tile rectangles: the level's extent.
TileRect Bounds(const std::vector<Room>& rooms);
// Invalid when the player stands in no room of this level.
Summary Describe(const Layout& layout, Position player);
// One spoken line: the level, the place and share seen, each side, then the
// landmarks found, nearest first, with their distance and direction.
std::string Speak(const Summary& summary, const std::string& levelName,
	const EntityModel::Settings& scan, const Strings::Table& strings, std::vector<Landmark> landmarks = {});
}
