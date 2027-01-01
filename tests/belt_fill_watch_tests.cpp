#include "belt_fill_watch.h"
#include "test_support.h"

#include <array>
#include <optional>

using namespace D2RAccess;

int main() {
	BeltFillWatch::Watch watch;
	AnswerClock clock{.ms = 1000, .host = true, .turns = 5};
	watch.Start({7, 8}, clock);
	const std::array<uint32_t, 3> both{1, 7, 8}, one{1, 8};
	Check(watch.Waits() && !watch.Look(one, clock), "one of two in is not yet the outcome");
	clock.ms += 20;
	Check(watch.Look(both, clock) == 2, "all in is told at once");
	Check(!watch.Waits() && !watch.Look(both, clock), "and once");
	watch.Start({7, 8}, clock);
	std::optional<int> in;
	for (int update = 0; update < 8 && !in; ++update) {
		clock.ms += 17;
		++clock.turns;
		in = watch.Look(one, clock);
	}
	Check(in == 1, "what the game left out is not counted");
	Passed();
	return 0;
}
