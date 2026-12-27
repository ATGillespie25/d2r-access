#pragma once

#include <cstdint>

// A press of F on a way out while the last change of area still settles (warp_guard.h): kept, and carried out when that
// is over. What ends it sooner. Pure, unit-tested (tests/kept_press_tests.cpp). docs/keyboard-actions.md
namespace D2RAccess::KeptPress {
enum class Step : uint8_t {
	Wait,
	Go,       // the guard is over: to be carried out now
	Gone,     // the way out is no longer there
	Left,     // the player is in another area
	TookOver, // the player opened a menu meanwhile
	NoGame,   // another game, or none
};
struct Look {
	uint64_t session = 0;
	int level = 0;       // 0 while it is not known, between two areas
	bool inPlay = false;
	bool busy = false;   // the guard holds
	bool lost = false;   // the way out is known to be gone
};

class Kept {
public:
	void Start(uint64_t session, int level) { *this = {}; active_ = true; session_ = session; level_ = level; }
	void Drop() { active_ = false; }
	bool Active() const { return active_; }
	// Every update, out of play too. Anything but Wait is its end.
	Step Tick(const Look& look) {
		if (!active_) return Step::Wait;
		const Step step = Next(look);
		active_ = step == Step::Wait;
		return step;
	}
private:
	Step Next(const Look& look) {
		if (look.session != session_) return Step::NoGame;
		if (!look.level) return Step::Wait;
		if (!level_) level_ = look.level;
		if (look.level != level_) return Step::Left;
		// A change of area takes the player out of play before it shows: only back in play is it known to have been a menu.
		if (!look.inPlay) { away_ = true; return Step::Wait; }
		if (away_) return Step::TookOver;
		if (look.lost) return Step::Gone;
		return look.busy ? Step::Wait : Step::Go;
	}
	bool active_ = false, away_ = false;
	uint64_t session_ = 0;
	int level_ = 0;
};
}
