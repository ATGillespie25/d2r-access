#include "explore_goal.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::ExploreGoal {
namespace {
// Squared distance from a point to a room, zero inside it.
double DistanceSquared(const NativeRooms::Bounds& bounds, Position point) {
	const double dx = point.x < bounds.minX ? bounds.minX - point.x : (point.x >= bounds.maxX ? point.x - (bounds.maxX - 1) : 0);
	const double dy = point.y < bounds.minY ? bounds.minY - point.y : (point.y >= bounds.maxY ? point.y - (bounds.maxY - 1) : 0);
	return dx * dx + dy * dy;
}
}

std::vector<Choice> Ranked(const RoomGraph::Graph& graph, const Navigation::Grid& grid,
	const std::vector<NativeRooms::Room>& explored, Position player, const std::vector<uint64_t>& refused) {
	const size_t from = NativeRooms::Containing(graph.rooms, player);
	if (from == NativeRooms::None) return {};
	// Hops are the same in both directions, so one search from the player's
	// room measures every room of the level.
	const auto hops = RoomGraph::Distances(graph, from, &grid);
	std::vector<std::pair<double, Choice>> found;
	for (size_t room = 0; room < graph.rooms.size(); ++room) {
		if (room == from || hops[room] == RoomGraph::NoRoute) continue;
		const auto id = graph.rooms[room].id;
		if (std::any_of(explored.begin(), explored.end(), [id](const auto& known) { return known.id == id; })
			|| std::find(refused.begin(), refused.end(), id) != refused.end()) continue;
		found.push_back({DistanceSquared(NativeRooms::Subtiles(graph.rooms[room]), player), {room, hops[room]}});
	}
	std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) {
		return a.second.hops != b.second.hops ? a.second.hops < b.second.hops : a.first < b.first;
	});
	std::vector<Choice> ranked;
	for (const auto& [distance, choice] : found) ranked.push_back(choice);
	return ranked;
}
}
