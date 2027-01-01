#include "route_finder.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace D2RAccess::RouteFinder {
namespace {
// Native movement trace 0x364700 allows diagonal destination steps.
struct Step { int x, y; double length; };
const std::array<Step, 8> Steps{{{-1,0,1},{1,0,1},{0,-1,1},{0,1,1},
	{-1,-1,std::numbers::sqrt2},{1,-1,std::numbers::sqrt2},{-1,1,std::numbers::sqrt2},{1,1,std::numbers::sqrt2}}};
constexpr uint16_t Blank = 0x20; // native unknown subtile, as World::Cell reads it
constexpr int MinRadius = 16;    // always search at least the local neighbourhood

int Cell(double value) { return static_cast<int>(std::lround(value)); }
double Length(Position p) { return std::hypot(p.x, p.y); }

// Whether the body fits on a cell: not at all, or only if somebody of Settings::held were not there.
enum Fit : uint8_t { Shut, Free, Taken };

// A flat copy of the collision inside one box. The World keeps a list of
// rooms and scans it linearly per lookup, which a whole-box search would pay
// for on every cell; blitting each room's rectangle once costs one pass.
struct Field {
	int x = 0, y = 0, width = 0, height = 0;
	std::vector<uint8_t> open, covered; // Fit; a room covering a point owns it, as World::Cell does
	bool Inside(int cx, int cy) const { return cx >= x && cy >= y && cx < x+width && cy < y+height; }
	size_t Index(int cx, int cy) const { return static_cast<size_t>(cy-y)*width + (cx-x); }
};

Field Copy(const CollisionWorld::World& world, int left, int top, int width, int height, CollisionWorld::Layer layer, const std::vector<Held>& held) {
	const size_t cells = static_cast<size_t>(width) * height;
	Field field{left, top, width, height, std::vector<uint8_t>(cells, 0), std::vector<uint8_t>(cells, 0)};
	for (const auto& room : world.rooms) {
		const int x0 = std::max(left, room.x), x1 = std::min(left+width, room.x+room.width);
		const int y0 = std::max(top, room.y), y1 = std::min(top+height, room.y+room.height);
		for (int y = y0; y < y1; ++y) {
			for (int x = x0; x < x1; ++x) {
				const size_t source = static_cast<size_t>(y-room.y)*room.width + (x-room.x);
				if (source >= room.cells.size()) continue;
				const size_t index = field.Index(x, y);
				if (field.covered[index]) continue;
				field.covered[index] = 1;
				const uint16_t raw = room.cells[source];
				if (raw & Blank) continue; // unknown: never routed through, never a wall
				const auto flags = layer == CollisionWorld::Layer::Terrain ? CollisionWorld::TerrainCollisionFlags(raw) : raw;
				field.open[index] = (flags & world.walkingMask) ? Shut : Free;
			}
		}
	}
	// The body must fit, exactly as the native footprint dispatch tests it.
	if (world.bodyPattern != 0) {
		const auto raw = field.open;
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				auto& cell = field.open[static_cast<size_t>(y)*width + x];
				if (!cell) continue;
				for (int dy = -1; dy <= 1 && cell; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						if (!CollisionWorld::InBody(world.bodyPattern, dx, dy)) continue;
						const int nx = x+dx, ny = y+dy;
						// Outside the box the body cannot be proved to fit.
						if (nx < 0 || ny < 0 || nx >= width || ny >= height || !raw[static_cast<size_t>(ny)*width + nx]) {
							cell = Shut;
							break;
						}
					}
				}
			}
		}
	}
	for (const auto at : held)
		for (int dy = -1; dy <= 1; ++dy)
			for (int dx = -1; dx <= 1; ++dx)
				if (((!dx && !dy) || CollisionWorld::InBody(world.bodyPattern, dx, dy)) && field.Inside(at.x+dx, at.y+dy))
					if (auto& cell = field.open[field.Index(at.x+dx, at.y+dy)]; cell == Free) cell = Taken;
	return field;
}

Route Search(const CollisionWorld::World& world, Position target, const Settings& settings, int radius) {
	Route route;
	const int startX = Cell(world.player.x), startY = Cell(world.player.y);
	const int side = 2*radius + 1;
	Field field = Copy(world, startX - radius, startY - radius, side, side, settings.layer, settings.held);
	const int goalX = Cell(target.x), goalY = Cell(target.y);
	const size_t start = field.Index(startX, startY);
	std::vector<int32_t> parent(field.open.size(), -1);
	std::vector<double> length(field.open.size(), 0);
	std::vector<size_t> queue{start};
	// The native trace never retests the origin: a body overlapping its own
	// cell must still be able to leave it.
	parent[start] = static_cast<int32_t>(start);
	if (field.open[start] == Taken) field.open[start] = Free;
	// Breadth first, but a step in among those who stand there costs `throughSteps` more: it waits in a line of its
	// own, and both lines are in the order of their costs. With nobody held neither line is looked at.
	struct Entry { size_t cell, from; double step; int32_t cost; };
	std::vector<Entry> entries;
	size_t entered = 0;
	std::vector<int32_t> cost(settings.held.empty() ? 0 : field.open.size(), 0);
	std::vector<uint8_t> through(cost.size(), 0);
	std::vector<uint8_t> ends(settings.ends.empty() ? 0 : field.open.size(), 0);
	for (const auto at : settings.ends) if (field.Inside(Cell(at.x), Cell(at.y))) ends[field.Index(Cell(at.x), Cell(at.y))] = 1;
	size_t best = start;
	double bestDistance = std::hypot(static_cast<double>(startX-goalX), static_cast<double>(startY-goalY));
	// Reached for the first time, which is the cheapest. True at the goal.
	const auto reach = [&](size_t next, size_t from, double step) {
		const int nx = field.x + static_cast<int>(next % field.width), ny = field.y + static_cast<int>(next / field.width);
		parent[next] = static_cast<int32_t>(from);
		length[next] = length[from] + step;
		if (!cost.empty()) through[next] = through[from] || field.open[next] == Taken;
		const double distance = std::hypot(static_cast<double>(nx-goalX), static_cast<double>(ny-goalY));
		const bool among = !cost.empty() && (through[next] || through[best]);
		if (distance < bestDistance && (!among || bestDistance > settings.arrivalDistance)) { bestDistance = distance; best = next; }
		if (ends.empty() ? nx != goalX || ny != goalY : !ends[next]) return false;
		best = next;
		return route.reachable = true;
	};
	for (size_t head = 0; head < queue.size() || entered < entries.size();) {
		size_t index = 0;
		if (entered < entries.size() && (head == queue.size() || entries[entered].cost < cost[queue[head]])) {
			const auto entry = entries[entered++];
			if (parent[entry.cell] >= 0) continue;
			cost[entry.cell] = entry.cost;
			index = entry.cell;
			if (reach(index, entry.from, entry.step)) break;
		} else index = queue[head++];
		const int x = field.x + static_cast<int>(index % field.width);
		const int y = field.y + static_cast<int>(index / field.width);
		for (const auto step : Steps) {
			const int nx = x + step.x, ny = y + step.y;
			if (!field.Inside(nx, ny)) continue;
			const size_t next = field.Index(nx, ny);
			if (parent[next] >= 0 || !field.open[next]) continue;
			if (settings.layer == CollisionWorld::Layer::Movement && step.x && step.y
				&& !field.open[field.Index(nx, y)] && !field.open[field.Index(x, ny)]) continue;
			if (!cost.empty()) {
				const int32_t along = cost[index] + 1;
				if (field.open[next] == Taken && field.open[index] != Taken) {
					entries.push_back({next, index, step.length, along + settings.throughSteps});
					continue;
				}
				cost[next] = along;
			}
			if (reach(next, index, step.length)) { queue.clear(); entries.clear(); head = entered = 0; break; }
			queue.push_back(next);
		}
	}
	if (best == start) return route; // nothing reachable leads toward the target
	// Walk the parents back to the player, then read the route forwards.
	for (size_t index = best; index != start; index = static_cast<size_t>(parent[index]))
		route.path.push_back({static_cast<double>(field.x + static_cast<int>(index % field.width)),
			static_cast<double>(field.y + static_cast<int>(index / field.width))});
	std::reverse(route.path.begin(), route.path.end());
	route.length = length[best];
	route.through = !cost.empty() && through[best];
	// Aim where the route will be in a few cells, not at the adjacent cell:
	// that is what turns a corner early instead of hugging it.
	Position aim = route.path.back();
	double travelled = 0;
	Position previous{static_cast<double>(startX), static_cast<double>(startY)};
	for (const auto point : route.path) {
		travelled += Length({point.x - previous.x, point.y - previous.y});
		previous = point;
		if (travelled >= settings.lookAhead) { aim = point; break; }
	}
	const Position heading{aim.x - world.player.x, aim.y - world.player.y};
	const double distance = Length(heading);
	if (distance <= 0) return route;
	route.heading = {heading.x / distance, heading.y / distance};
	route.known = true;
	return route;
}
}

Route FindRoute(const CollisionWorld::World& world, Position target, const Settings& settings) {
	const Position straight{target.x - world.player.x, target.y - world.player.y};
	const int radius = static_cast<int>(std::clamp(std::ceil(Length(straight)) + settings.lookAhead,
		static_cast<double>(MinRadius), settings.searchRadius));
	const auto route = Search(world, target, settings, radius);
	// A winding route can leave the box its straight line fits in, and so can one round somebody.
	const int widest = static_cast<int>(settings.searchRadius);
	return (route.reachable && !route.through) || radius >= widest ? route : Search(world, target, settings, widest);
}

namespace {
// Where the player stands, with the fraction of a subtile the collision cell drops.
Position Exact(const CollisionWorld::World& world) {
	return {world.player.x + world.subtileFraction.x, world.player.y + world.subtileFraction.y};
}
}

bool Reaches(const CollisionWorld::World& world, const Route& route, Position target, const Settings& settings) {
	const auto player = Exact(world);
	if (Length({target.x - player.x, target.y - player.y}) <= settings.arrivalDistance) return true;
	if (!route.known || route.path.empty()) return false;
	const auto end = route.path.back();
	return Length({target.x - end.x, target.y - end.y}) <= settings.arrivalDistance;
}
}
