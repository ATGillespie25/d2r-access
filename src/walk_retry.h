#pragma once

#include "auto_walk.h"
#include "play_reach.h"
#include "collision_world.h"

// Whether a walk the game would not carry on is planned again. Pure, unit-tested with walk_leg.h.
namespace D2RAccess::WalkLeg {
class Retries {
public:
	static constexpr int Most = 3;       // GUESS: how often in one walk
	static constexpr double Spot = AutoWalk::Settings{}.wanderRadius; // no farther off than this it is stuck where it was
	// It is stuck at `at`. Twice at one spot is the end: the player is waiting, and going round did not help. What was
	// learnt of the ground stays, so the next press plans round more of it.
	bool Again(CollisionWorld::Position at) {
		if (count_ >= Most || (count_ && Play::Distance(at, last_) <= Spot)) return false;
		++count_;
		last_ = at;
		return true;
	}
private:
	int count_ = 0;
	CollisionWorld::Position last_;
};
}
