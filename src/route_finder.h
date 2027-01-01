#pragma once

#include "collision_world.h"

#include <vector>

// The route a walk takes over the loaded floor, proved on the game's own collision map: a dungeon corridor
// is followed and corners are turned. Pure logic over the collision World the terrain reader copies, so it
// is unit-tested without the game.
namespace D2RAccess::RouteFinder {
using CollisionWorld::Position;

// A cell somebody stands on.
struct Held { int x = 0, y = 0; };

struct Settings {
	CollisionWorld::Layer layer = CollisionWorld::Layer::Terrain; // Movement: a retreat, which goes through nobody, standing or not
	// Who the route goes round. Where that is more than `throughSteps` longer than straight through them, it goes
	// through: up to them, that is, and nobody shuts the only way.
	std::vector<Held> held;
	int throughSteps = 0;
	// Where given, the route ends at the nearest of these cells, not at the target, and is reachable only if it gets to one.
	// The cell the player stands on is none of them.
	std::vector<Position> ends;
	// Distances are collision subtiles, the unit the scanner speaks as
	// steps. Navigation policy, not game constants: a GUESS each, but for searchRadius.
	//
	// The search box is half-sided by searchRadius: as wide as the game keeps
	// collision around the player (native_world.cpp holds a 152-subtile
	// window) plus the look-ahead, so anything the level-wide catalogue can
	// name can also be routed to. The box is still cut to the target's actual
	// distance, so a near target searches a small one and pays a small cost.
	double searchRadius = 158;
	double lookAhead = 8;       // route length that chooses the heading
	// Within this the target counts as reached: the keyboard's use reach. Two bodies
	// side by side stand sqrt(5) apart, so a smaller one never sees an NPC reached.
	// Nobody is gone through to get nearer than this.
	double arrivalDistance = 3;
};

struct Route {
	bool known = false;     // a first leg was proved on the collision map
	bool reachable = false; // the search reached the target itself, or one of Settings::ends
	bool through = false;   // it leads through somebody of Settings::held
	Position heading{};     // unit vector in world cells
	double length = 0;      // route length to the sub-goal, in cells
	std::vector<Position> path; // player cell -> sub-goal cell
};

// Bounded route search. The terrain layer leaves out whoever stands on the
// floor, but for Settings::held. When the target is unreachable or its
// room is not loaded, the route heads for the reachable cell nearest to it.
Route FindRoute(const CollisionWorld::World& world, Position target, const Settings& settings);
// Whether the player or the route's end gets within interaction distance of `target`;
// an object can occupy its own destination cell.
bool Reaches(const CollisionWorld::World& world, const Route& route, Position target, const Settings& settings);
}
