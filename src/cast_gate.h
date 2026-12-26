#pragma once

#include <cstdint>

// After a cast was given to the game nothing else may be asked of the character until it is over: an
// order to walk or to cast given before it is lost, or loses the cast. Pure; docs/skill-hotkeys.md.
namespace D2RAccess::CastGate {
// Policy: a cast of which nothing shows by then keeps the player from moving no longer.
inline constexpr uint64_t UnseenMs = 300;

class Gate {
public:
	void Sent(uint64_t now) { waits_ = true; begun_ = false; sent_ = now; }
	// Every update. `acting`: the character is in the middle of a blow or a cast.
	void Tick(bool acting, uint64_t now) {
		if (!waits_) return;
		if (acting) begun_ = true;
		else if (begun_ || now - sent_ >= UnseenMs) waits_ = false;
	}
	bool Shut() const { return waits_; }
	void Clear() { *this = {}; }
private:
	bool waits_ = false, begun_ = false;
	uint64_t sent_ = 0;
};
}
