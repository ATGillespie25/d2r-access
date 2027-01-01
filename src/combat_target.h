#pragma once

#include "entity_model.h"
#include "navigation_grid.h"
#include "collision_world.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// The monsters the fighting keys can mean, nearest first, and how one is fought.
// Which of them is meant is the current target's to say (current_target.h).
// Pure logic over the entities and the reachability grid the scanner already
// reads, so it is unit-tested without the game.
namespace D2RAccess::CombatTarget {
using CollisionWorld::Position;

struct Candidate {
	EntityModel::Entity entity;
	double distance = 0; // straight line, in subtiles
	int steps = -1;      // walking steps; -1 when no way to it is known
	bool sight = false;  // nothing stands between the player and it
	int apart = 0;       // AttackReach::MonsterDistance, for a blow
};

// Navigation policy, not a game constant: a GUESS. Distances are collision subtiles.
struct Settings {
	double range = 60; // a monster farther off than this is not offered
};

// The living enemies among `entities` within range, nearest first: by walking
// steps, so a monster behind a wall counts as far as the way round to it, and
// the ones with no known way to them last, by straight line.
std::vector<Candidate> Rank(const CollisionWorld::World& world, const Navigation::Grid& grid,
	const std::vector<EntityModel::Entity>& entities, const Settings& settings = {});

// The part of the world a sighted player sees, the character at its middle.
// Policy, not read from the game: a 16:9 screen (the user's is 1920x1080)
// that shows as much of the world from top to bottom as the original 600
// pixels did, at 32 by 16 of those pixels to a subtile. INFERRED, not measured.
struct Screen {
	double halfWidth = 33;  // |x - y| of an offset: 1067 / 2 pixels either side
	double halfHeight = 37; // |x + y| of an offset: 600 / 2 pixels above and below
};
// Whether `at` is on the screen around `player`. Only what is on screen can be
// clicked, so only that is fought or used.
inline bool OnScreen(Position player, Position at, const Screen& screen = {}) {
	const double dx = at.x - player.x, dy = at.y - player.y;
	return std::abs(dx - dy) <= screen.halfWidth && std::abs(dx + dy) <= screen.halfHeight;
}
// The place in `corpses` of the nearest one on screen; none when there is none.
std::optional<size_t> NearestOnScreen(Position player, const std::vector<Position>& corpses, const Screen& screen = {});

// A shot or a spell is loosed from this near, in subtiles; what the game does from farther off is not measured.
inline constexpr double RangedReach = 24;
// Rangefinding: whether to strike from here or close the distance first.
struct Reach {
	bool ranged = false;
	double range = 0; // how far the attack carries, in subtiles, and how near is walked up to; a ranged attack also needs sight
	// AttackReach::MeleeRange, when the weapon could be read: then a blow lands by the game's rule, not from `range`.
	std::optional<int> melee{};
};
enum class Move { Strike, Close, Unreachable };
Move Decide(const Candidate& target, const Reach& reach);

// Keeping a ranged fight at range, as a player does and as the game's own
// ranged monsters do: when a monster closes, fall back to ground that puts more
// distance between, shoot from there, and fall back again. Where there is no
// such ground -- a corner, a dead end, monsters on every side -- the character
// stands and fights. A GUESS each.
struct Spacing {
	double tooClose = 9; // a monster nearer than this is closing on the player
	double gain = 3;     // ground to fall back to is at least this much farther from every monster
	double enough = 16;  // past this, more distance is not worth a longer walk
	int leg = 14;        // the longest walk back, in walking steps
	size_t views = 48;   // how many of the best places are looked at for a view of the monster fought
};
// The distance from a place to the nearest monster; very large when there is none.
double Clearance(Position from, const std::vector<Position>& threats);
// Whether a monster has come nearer than a ranged fight allows.
bool Closing(Position player, const std::vector<Position>& threats, const Spacing& spacing = {});

struct Ground {
	bool found = false;
	Position cell;
	double clearance = 0; // how far the nearest monster is from there
};
// Where to fall back to: a cell the body walks straight to, farther from every
// monster than the player stands now, still within `range` of `target` and
// with a clear view of it, so the next shot is loosed from there. Nothing is
// found when no cell is all of that: the character is cornered.
Ground FallBack(const CollisionWorld::World& world, const Navigation::Grid& grid, const std::vector<Position>& threats,
	Position target, double range, const Spacing& spacing = {});
}
