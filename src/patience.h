#pragma once

#include <cstdint>

// The end of a wait for something that may never show. Updates and time both have to pass: updates alone are as long as
// the player's screen makes them, a tenth of a second at 144 a second where 7 a second take two, and time alone can pass
// between two of them, before the game has had one to show it in. Pure. docs/time-limits.md
namespace D2RAccess {
class Patience {
public:
	constexpr Patience(int updates, uint64_t ms) : updates_(updates), ms_(ms) {}
	constexpr void Begin(uint64_t now) { seen_ = 0; since_ = now; }
	// Once in each update of the wait.
	constexpr bool Over(uint64_t now) { return ++seen_ >= updates_ && now - since_ >= ms_; }
private:
	int updates_, seen_ = 0;
	uint64_t ms_, since_ = 0;
};
}
