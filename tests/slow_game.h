#pragma once

#include "answer_wait.h"

#include <cstdint>

// A game played one update of the mod after another, for tests of what waits for its answer.
struct SlowGame {
	uint64_t frameMs = 16, turnMs = 40;
	bool host = true, turning = true; // `turning`: the game's thread makes turns
	uint64_t ms = 5000, lastTurn = 5000, turns = 7;
	D2RAccess::AnswerClock Now() const { return {.ms = ms, .host = host, .turns = turns}; }
	// The next update.
	D2RAccess::AnswerClock Next() {
		ms += frameMs;
		if (host && turning && ms - lastTurn >= turnMs) { lastTurn = ms; ++turns; } // one at the most was asked for
		return Now();
	}
};
