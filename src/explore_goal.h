#pragma once

#include "navigation_grid.h"
#include "collision_world.h"
#include "room_graph.h"

#include <cstdint>
#include <vector>

// Where to walk to find new ground: the rooms never yet explored, by how many
// rooms away they are, which is what a sighted player reads off the automap's
// dark edge. Pure logic over the level's room graph and the exploration
// memory, unit-tested without the game.
namespace D2RAccess::ExploreGoal {
using CollisionWorld::Position;

struct Choice {
	size_t room = NativeRooms::None; // index into the graph's rooms
	int hops = 0;                    // rooms between the player and it, itself included
};

// The rooms to explore, fewest rooms away first, then by their near edge.
// `explored` is the ground already known (TerrainService::ExploredRooms);
// `refused` holds the ids of rooms not to be walked to: cut off, or already
// given up on. A border the grid proves closed is not walked through. Empty
// when every room that can be reached is explored, or when the player stands
// in no room of the graph.
std::vector<Choice> Ranked(const RoomGraph::Graph& graph, const Navigation::Grid& grid,
	const std::vector<NativeRooms::Room>& explored, Position player,
	const std::vector<uint64_t>& refused = {});
}
