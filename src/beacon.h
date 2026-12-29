#pragma once

#include "radar.h"

#include <vector>

// The route a walk takes over the loaded floor, proved on the game's own collision map: a dungeon corridor
// is followed and corners are turned. Named for the beacon it was written for, which is gone. Pure logic
// over the collision World the terrain reader copies, so it is unit-tested without the game.
namespace D2RAccess::Beacon {
using Radar::Position;

struct Settings {
	Radar::Layer layer = Radar::Layer::Terrain; // movement commands may also avoid live unit footprints
	// Distances are collision subtiles, the unit the scanner speaks as
	// steps. Navigation policy, not game constants.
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
	double arrivalDistance = 3;
};

struct Route {
	bool known = false;     // a first leg was proved on the collision map
	bool reachable = false; // the search reached the target itself
	Position heading{};     // unit vector in world cells
	double length = 0;      // route length to the sub-goal, in cells
	std::vector<Position> path; // player cell -> sub-goal cell
};

// Bounded route search on the terrain layer: monsters and players standing in
// a doorway do not reroute the player. When the target is unreachable or its
// room is not loaded, the route heads for the reachable cell nearest to it.
Route FindRoute(const Radar::World& world, Position target, const Settings& settings);
// Whether the player or the route's end gets within interaction distance of `target`;
// an object can occupy its own destination cell.
bool Reaches(const Radar::World& world, const Route& route, Position target, const Settings& settings);
}
