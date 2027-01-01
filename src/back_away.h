#pragma once

#include "native_rooms.h"
#include "navigation_grid.h"
#include "collision_world.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

// Where a player who wants to get away goes, and how the choice is kept steady while everything moves.
// Pure logic over the collision World and the grid a look already builds, so it is unit-tested, by whole
// chases too, without the game. steer_service.h walks it and speaks. docs/back-away.md
namespace D2RAccess::BackAway {
using CollisionWorld::Position;

// Something to get away from.
struct Foe {
	uint32_t id = 0;
	Position at{};
	bool target = false; // the current target, which weighs more than all the others together
	double tough = 1;    // what cutting through it costs: a plain unhurt one 1
	size_t name = 0;     // alike for those the player hears by the same name; 0 is like no other
};

// Policy, not game constants. Distances are collision subtiles. docs/back-away.md says which are to be tuned by ear.
struct Settings {
	double slack = 1;        // a way may pass an enemy this much nearer than now, never end nearer: cells are whole
	double leg = 24;         // the farthest a place to go is chosen, along the way there
	double shortest = 3;     // and the nearest
	double startGain = 3;    // standing, a way must leave the enemies this much farther off to be worth taking
	double keepGain = 0.5;   // on the way, this much
	double targetShare = 2.0 / 3; // of the whole weight, the current target's when there are others
	double lengthCost = 0.25;     // each step of the way there, against each subtile gained
	double pocketCost = 3;        // each subtile the way on from a place leads back toward the enemies
	double pocketMost = 60;       // and a place with no way on at all
	double roomWorth = 8;         // open ground all round a place, against none
	double turnCost = 6;          // turning a quarter away from the way now taken; half a turn costs twice that
	double change = 4;            // another place must be this much better to give up the one chosen
	double nearly = 6;            // so near it the next place is chosen
	double stretch = 8;           // the part of the way that its direction is told by
	double order = 20;            // the farthest an order to walk is given (AutoWalk)
	size_t most = 12;             // enemies weighed, the nearest first
	// Ringed (Find). An enemy's zone is the ground within `fit + closing * the way to run` of it.
	double fit = 2;               // the body beside an enemy's centre
	double closing = 0.25;        // GUESS: how far the flanks come in while the character runs, per subtile run
	double roomy = 6;             // a gap that keeps this far from every enemy is as good as open ground
	double narrowCost = 2;        // and each subtile less than that
	double cutPrice = 12;         // subtiles an enemy on the way through costs, times its `tough`
	double cutChange = 6;         // another enemy to cut through must be this much better than the one chosen
	// Ground seen before (Ground::known).
	double unseenCost = 8;        // the most a place pays when its ways on lead to ground not known
	double pastEdge = 4;          // how far past the edge of the screen that is asked
};

struct Ground {
	const CollisionWorld::World& world;
	const Navigation::Grid& grid;                     // its terrain layer: what stands on the floor is no wall
	const std::vector<NativeRooms::Room>* rooms = nullptr; // this level's: ground outside them is another area's
	std::function<bool(Position)> known{}; // seen before; empty: nothing can be told, and nothing is preferred
};

struct Way {
	Position goal{};
	Position heading{};          // of its first stretch, a unit vector
	std::vector<Position> leg;   // from the player as far as they can go straight, never coming nearer an enemy
	double gain = 0;             // how much farther off the enemies are from there, weighed
};
// What there is to do, in the order it is tried.
enum class Out : uint8_t {
	Open, // a way that comes no nearer to any enemy
	Gap,  // none such: a way through a gap between them
	Cut,  // no gap: one of them to cut through
	Shut, // no way out even without them
};
struct Found {
	Out out = Out::Shut;
	std::optional<Way> way; // Open, Gap
	uint32_t through = 0;   // Cut: the enemy
	bool around = false;    // Cut: enemies on every side, as against one side and walls
	double tightest = 0;    // Gap: how near an enemy the way passes
};
// `foes` are fled; `beyond` are others on screen, too far off to flee but not to be run into. `last`: the
// answer before, whose way or whose enemy is kept for as long as nothing is clearly better.
Found Find(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond = {},
	const Found* last = nullptr, const Settings& settings = {});
// The way of an Open answer, or nothing.
std::optional<Way> Choose(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond = {},
	const Way* last = nullptr, const Settings& settings = {});

// The unit direction away from `foes` with walls left out of account, for a hop that crosses them.
Position Clear(Position player, const std::vector<Foe>& foes);
}
