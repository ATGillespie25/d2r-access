#pragma once

#include "answer_wait.h"

#include <cstdint>
#include <optional>

// The game says nothing when it refuses to equip an item: the item simply stays in hand. So a press on an equipment slot
// or a belt key with an item in hand was refused, if the same item is still there once the game has answered. A press with
// nothing in hand takes the item up and is owed nothing here. Pure state.
namespace D2RAccess::EquipAttempt {

// How recent an A press of the pad still counts as the one on the slot under focus: a few polls of the reader (33 ms each).
inline constexpr unsigned PressWindowMs = 150;
// How recent an X press of the pad still counts as the one that emptied the hand: as long as the server may take to answer.
inline constexpr unsigned DropWindowMs = 500;
// Policy, for a guest alone: room for the way to the host and back. A host sees its game answer (answer_wait.h).
inline constexpr uint64_t GuestMs = 500;

class Tracker {
public:
	// The press, with the runtime id of what was in hand as it was made, 0 for nothing.
	void Press(uint32_t held);
	// One update. `held`: what is in hand now, 0 for nothing, none when that can't be read. `down`: the click isn't over, and the
	// game answers it as the button comes up. `known`: the character doesn't meet the item's requirements, and then the game
	// sends no order. True once, when the item was refused.
	bool Update(std::optional<uint32_t> held, bool down, const AnswerClock& now, bool known = false);
	void Reset() { *this = {}; }
	bool Waits() const { return item_ != 0; }

private:
	uint32_t item_ = 0;
	bool up_ = false; // the click is over, and `wait_` runs
	AnswerWait wait_;
};

}
