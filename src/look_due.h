#pragma once

#include "collision_world.h"

#include <cstdint>
#include <optional>

// Whether a walk or a fight is to look at the world in this update. A whole look builds the map of the ground, which is
// too dear for every update, so each update reads a few facts, and a look is made when one of them is another than the last
// look had: every decision goes by whole cells, so between two such changes it would come out the same.
// Pure, unit-tested (tests/look_due_tests.cpp); MovementService::Due brings the facts. docs/answer-times.md#the-cost-of-a-look
namespace D2RAccess::LookDue {
// How long nothing may have changed before a look is made all the same: for what no fact here tells, a door somebody opened, an
// enemy coming nearer to one who only stands, and for the walk's own limits, which are times (docs/time-limits.md). No answer
// waits for it. At a slow pace of updates it is still one update at least.
inline constexpr uint64_t RestMs = 200;

// What the character can do now. Busy: an order would be lost, to a cast as well (WalkLeg::Walk::Busy).
enum class Able : uint8_t { Unknown, Standing, Moving, Busy };

struct Facts {
	uint64_t now = 0;
	std::optional<CollisionWorld::Position> player; // absent when it can't be read
	Able able = Able::Unknown;
	uint64_t living = 0;  // stands for which monsters live round the character: another when one comes, goes or dies
	uint32_t thing = 0;   // the id of the one thing gone for, and where it is: absent when it is not there
	std::optional<CollisionWorld::Position> thingAt;
	bool waits = false;   // the last look had an order to give, and the character is free for it now
	uint64_t orderFrom = 0; // from when on a character that stands may be ordered again; 0 for none
};

class Watch {
public:
	// Something is begun: the next update looks.
	void Ask() noexcept { asked_ = true; }
	// Once an update while something is under way. True counts as looked.
	bool Due(const Facts& facts);
private:
	bool Changed(const Facts& facts) const;
	bool asked_ = true;
	Facts seen_; // as the last look had them
};
}
