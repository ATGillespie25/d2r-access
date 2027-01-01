#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>

// How fast the game's updates come, for the log: where a player reports that something came late or was not said, it shows
// whether the game was slow. Pure, unit-tested (tests/update_pace_tests.cpp).
namespace D2RAccess {
class UpdatePace {
public:
	static constexpr uint64_t WindowMs = 5000; // as long as the line of a test, so that the two compare
	static constexpr uint64_t Marked = 2;      // another pace: this many times as fast or as slow (MARKED in pace.py)

	enum class Why : uint8_t { First, Area, Changed };
	struct Line {
		Why why = Why::First;
		uint64_t tenths = 0;  // updates in ten seconds
		uint64_t longest = 0; // ms, the longest time between two
	};
	// Once an update. `place`: the area the player is in, another number for each and for each game, 0 for none. The line to
	// log: for the first window, for the first one in each area, and when the pace is another than the line before told.
	std::optional<Line> Next(uint64_t place, uint64_t now) {
		if (place && place != place_) {
			if (place_ || told_) why_ = Why::Area;
			place_ = place;
			Open(now); // the loading is no part of it
			return {};
		}
		if (!open_) { Open(now); return {}; }
		++updates_;
		longest_ = (std::max)(longest_, now - last_);
		last_ = now;
		const uint64_t passed = now - since_;
		if (passed < WindowMs) return {};
		const Line line{why_.value_or(Why::Changed), updates_ * 10000 / passed, longest_};
		Open(now);
		if (!why_ && line.tenths * Marked > told_ && line.tenths < told_ * Marked) return {};
		why_.reset();
		told_ = line.tenths;
		return line;
	}
private:
	void Open(uint64_t now) { open_ = true; since_ = last_ = now; updates_ = longest_ = 0; }
	std::optional<Why> why_ = Why::First;
	uint64_t place_ = 0, since_ = 0, last_ = 0, updates_ = 0, longest_ = 0, told_ = 0;
	bool open_ = false;
};
}
