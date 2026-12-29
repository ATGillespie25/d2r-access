#pragma once

#include "play_command.h"
#include "skill_cast_plan.h"

#include <cstdint>
#include <utility>

// When an order pressed right after a skill key has its turn. The tap's cast ends what is under way, and an order begun
// before it goes out ends the tap: so the order waits until the tap has cast, and both are done. While the tap walks up
// to its enemy that is so only for an order meant as the next in a row, as it is for a second skill key. Pure,
// unit-tested (tests/order_turn_tests.cpp). docs/skill-hotkeys.md#an-order-after-a-tap
namespace D2RAccess::OrderTurn {
using Play::Command;

// As long as a second skill key waits for the first (SkillPress::QueueMs). Past it the last thing asked for goes first.
// It is also how far apart two presses are still meant one after the other.
inline constexpr uint64_t LongestMs = SkillCastPlan::HandMs;
inline constexpr uint64_t WalkMs = 8000; // Policy: and behind a tap that walks up, as SkillPress::WalkMs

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
	bool walks = false;  // and is on its way to its enemy
	uint64_t tapped = 0; // when a skill key was last pressed
	bool later = false;  // a skill key or one that walks was pressed since the last look
};
struct Answer {
	Command command = Command::None;  // to be carried out now
	Command replaced = Command::None; // one that waited, and is not to be any more
	bool drops = false;               // the tap has had its time, and is not to cast any more
	bool waited = false;              // `command` waited for the tap: what it says queues behind the fight's news
};

class Turn {
public:
	// Every update in play, with the command taken in it.
	Answer Look(Command pressed, const Now& now) {
		if (IsOrder(pressed)) {
			const uint64_t before = waiting_ == Command::None ? now.tapped : pressed_;
			const Command replaced = std::exchange(waiting_, Command::None);
			const bool rethought = now.walks && now.ms - before >= LongestMs;
			if (Waits(pressed) && now.uncast && !rethought) {
				waiting_ = pressed;
				pressed_ = since_ = now.ms;
				return {.replaced = replaced};
			}
			// The stop key ends the tap itself, and counts it among what it stopped.
			return {pressed, replaced, now.uncast && pressed != Command::Stop};
		}
		if (pressed != Command::None || waiting_ == Command::None) return {pressed};
		if (now.later) return {.replaced = Drop()};
		if (now.walks) since_ = now.ms;
		const bool late = now.walks ? now.ms - pressed_ >= WalkMs : now.ms - since_ >= LongestMs;
		if (now.uncast && !late) return {};
		return {.command = Drop(), .drops = now.uncast, .waited = true};
	}
	Command Waiting() const { return waiting_; }
	Command Drop() { return std::exchange(waiting_, Command::None); }
private:
	Command waiting_ = Command::None;
	uint64_t pressed_ = 0, since_ = 0; // `since_`: the tap walks no more
};
}
