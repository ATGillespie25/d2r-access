#pragma once

#include "native_rooms.h"
#include "navigation_grid.h"
#include "collision_world.h"

#include <cstddef>
#include <cstdint>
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
};

struct Ground {
	const CollisionWorld::World& world;
	const Navigation::Grid& grid;                     // its terrain layer: what stands on the floor is no wall
	const std::vector<NativeRooms::Room>* rooms = nullptr; // this level's: ground outside them is another area's
};

struct Way {
	Position goal{};
	Position heading{};          // of its first stretch, a unit vector
	std::vector<Position> leg;   // from the player as far as they can go straight, never coming nearer an enemy
	double gain = 0;             // how much farther off the enemies are from there, weighed
};
// The best place to go, or nothing: cornered. `foes` are never come nearer to; `beyond` are others on
// screen, too far off to flee but not to be run into. `last`: the way being taken, which is kept for as
// long as nothing is clearly better.
std::optional<Way> Choose(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond = {},
	const Way* last = nullptr, const Settings& settings = {});

// The unit direction away from `foes` with walls left out of account, for a hop that crosses them.
Position Clear(Position player, const std::vector<Foe>& foes);

// Which enemies count, from look to look: those within Near that can reach or see the player, else all
// on screen that can.
class Watch {
public:
	static constexpr double Near = 20;       // the owner's choice (docs/target-design.md)
	static constexpr double StillNear = 24;  // GUESS: one that counted goes on counting to here, so none flickers in and out
	static constexpr uint64_t RememberMs = 3000; // GUESS: out of sight they are still behind the player this long
	// `seen`: those on screen that can reach or see the player. `alive`: every enemy that was read,
	// wherever it is; one remembered that is not among them is dead or gone.
	void Look(Position player, const std::vector<Foe>& seen, const std::vector<uint32_t>& alive, uint64_t now);
	const std::vector<Foe>& Foes() const { return foes_; }
	const std::vector<Foe>& Beyond() const { return beyond_; }
	void Clear() { *this = {}; }
private:
	struct Known { Foe foe; uint64_t seenMs = 0; bool near = false; };
	std::vector<Known> known_;
	std::vector<Foe> foes_, beyond_;
};

// One hold of the key, look after look: the way taken, when it has none, and what is to be said of it.
class Course {
public:
	static constexpr uint64_t CorneredMs = 400;   // GUESS, to be settled by ear: nowhere to go for this long is said; the character stops at once
	static constexpr double CorneredAgain = 5;    // GUESS: and said again only once the player has got this far from there
	static constexpr double Turned = 0.55;        // radians off the word last said that make it news: past the half way to the next word, 0.39, by some
	static constexpr uint64_t SayAgainMs = 1000;  // GUESS, to be settled by ear: directions are said no closer together than this
	enum class Say { Nothing, Direction, Cornered };
	struct Step {
		const Way* way = nullptr; // null: stand still
		Say say = Say::Nothing;
	};
	void Start() { *this = {}; }
	Step Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now,
		const Settings& settings = {});
	const Way* Last() const { return way_ ? &*way_ : nullptr; }
private:
	std::optional<Way> way_;
	Position said_{};            // the way of the eight last said; zero for none
	uint64_t saidMs_ = 0;
	bool turned_ = false;        // the look before found it turned too
	bool looked_ = false, saidCornered_ = false;
	uint64_t corneredMs_ = 0;    // since when there is nowhere to go; 0 while there is
	Position corneredAt_{};
};
}
