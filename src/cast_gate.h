#pragma once

#include <cstdint>

// After a cast was given to the game nothing else may be asked of the character until it is over: an
// order to walk or to cast given before it is lost, or loses the cast. Pure; docs/skill-hotkeys.md.
namespace D2RAccess::CastGate {
// GUESS: a cast whose length isn't known counts as over by then, unless the character still shows it.
inline constexpr uint64_t UnseenMs = 300;
// READ in the documentation of Windows: GetTickCount64 moves on in steps of 10 to 16 ms, so a time read as over may be as much short of it.
inline constexpr uint64_t GrainMs = 16;

class Gate {
public:
	// `at`: when the order went out. `length`: how long the cast takes, 0 when that is not known.
	void Sent(uint64_t at, uint64_t length) { waits_ = true; sent_ = at; least_ = length ? length + GrainMs : UnseenMs; }
	// Every update. `acting`: the character is in the middle of a blow or a cast. That it no longer shows one ends
	// nothing before its time: the game stops showing a cast long before it takes the next.
	void Tick(bool acting, uint64_t now) {
		if (!acting && now - sent_ >= least_) waits_ = false;
	}
	bool Shut() const { return waits_; }
	void Clear() { *this = {}; }
private:
	bool waits_ = false;
	uint64_t sent_ = 0, least_ = 0;
};
}
