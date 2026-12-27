#pragma once

#include "play_command.h"
#include "skill_cast_plan.h"

#include <cstdint>
#include <utility>

// When an order pressed right after a skill key has its turn. The tap's cast ends what is under way, so an order begun
// before it goes out would be cancelled by it: the order waits until the tap has cast, and both are done. Pure,
// unit-tested (tests/order_turn_tests.cpp). docs/skill-hotkeys.md#an-order-after-a-tap
namespace D2RAccess::OrderTurn {
using Play::Command;

// As long as a second skill key waits for the first (SkillPress::QueueMs). Past it the last thing asked for goes first.
inline constexpr uint64_t LongestMs = SkillCastPlan::HandMs;

// The orders that move the character. Those that get away from something wait for nothing.
constexpr bool Waits(Command command) {
	return command == Command::Act || command == Command::ActInPlace || command == Command::WalkToTarget || command == Command::Explore;
}
constexpr bool IsOrder(Command command) { return Waits(command) || command == Command::Retreat || command == Command::Stop; }
// For the log.
constexpr const char* Name(Command command) {
	switch (command) {
	case Command::Act:          return "act";
	case Command::ActInPlace:   return "act in place";
	case Command::WalkToTarget: return "walk to the target";
	case Command::Explore:      return "explore";
	case Command::Retreat:      return "retreat";
	case Command::Stop:         return "stop";
	default:                    return "no order";
	}
}

struct Now {
	uint64_t ms = 0;
	bool uncast = false; // a skill key was tapped and has not cast yet
	bool later = false;  // a skill key or one that walks was pressed since the last look
};
struct Answer {
	Command command = Command::None;  // to be carried out now
	Command replaced = Command::None; // one that waited, and is not to be any more
	bool drops = false;               // the tap has had its time, and is not to cast any more
};

class Turn {
public:
	// Every update in play, with the command taken in it.
	Answer Look(Command pressed, const Now& now) {
		if (IsOrder(pressed)) {
			const Command replaced = std::exchange(waiting_, Command::None);
			if (Waits(pressed) && now.uncast) {
				waiting_ = pressed;
				since_ = now.ms;
				return {.replaced = replaced};
			}
			// The stop key ends the tap itself, and counts it among what it stopped.
			return {pressed, replaced, now.uncast && pressed != Command::Stop};
		}
		if (pressed != Command::None || waiting_ == Command::None) return {pressed};
		if (now.later) return {.replaced = Drop()};
		const bool late = now.ms - since_ >= LongestMs;
		if (now.uncast && !late) return {};
		return {.command = Drop(), .drops = now.uncast};
	}
	Command Waiting() const { return waiting_; }
	Command Drop() { return std::exchange(waiting_, Command::None); }
private:
	Command waiting_ = Command::None;
	uint64_t since_ = 0;
};
}
