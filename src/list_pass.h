#pragma once

#include "combat_target.h"

#include <cstdint>
#include <optional>

// When a list gone through press by press begins again at the nearest: once the spot of the last press is off the screen,
// for what is near is something else by then. A few steps end nothing, or pressing on the move would only ever name the
// nearest. Pure; docs/speech-design.md#101-jumps-scan-and-read-target
namespace D2RAccess::ListPass {
class Spot {
public:
	// A press at `at`. Whether the list begins again; no answer about where the player is leaves it as it was.
	bool Pressed(uint64_t session, int level, std::optional<CollisionWorld::Position> at) {
		const bool left = session != session_ || level != level_ || (at && at_ && !CombatTarget::OnScreen(*at, *at_));
		session_ = session;
		level_ = level;
		if (at || left) at_ = at;
		return left;
	}
private:
	std::optional<CollisionWorld::Position> at_;
	uint64_t session_ = 0;
	int level_ = 0;
};
}
