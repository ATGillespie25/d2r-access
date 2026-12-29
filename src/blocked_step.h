#pragma once

#include "collision_world.h"

#include <cstdint>

// What a held arrow key says when there is no step its way, which gives the game no order and so would be
// silence: once per wall. Pure policy, unit-tested. docs/keyboard-play.md#a-wall-the-arrows-run-into--2026-12-14
namespace D2RAccess::BlockedStep {
// GUESS: a held arrow met another wall once the character stands this far from where it said the last, in
// subtiles: more than the cell or two it shuffles along a ragged wall or is pushed by a crowd.
inline constexpr double AnotherWall = 3;

enum class Say {
	Nothing,
	Answer, // the first word a press gets: it cuts in
	News,   // after steps were taken: what is being said may finish
};
// One look of a held arrow at the ground ahead.
struct Look {
	CollisionWorld::Position heading; // the way the arrows ask for, a unit vector
	CollisionWorld::Position player;
	uint64_t session = 0;
	int level = 0;
	bool step = false;  // there is one, and it was ordered
	bool quiet = false; // the character is in the middle of a blow or down: what stops it is not the ground
};
class Watch {
public:
	Say See(const Look& look);
	// No arrow is held any more: the next press is answered for itself.
	void Release();
private:
	bool said_ = false, stepped_ = false;
	CollisionWorld::Position heading_{}, at_{}; // of the last look, and where the last wall was said
	uint64_t session_ = 0;
	int level_ = -1; // of the last look; kept past Release
};
}
