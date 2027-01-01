#include "update_pace.h"
#include "test_support.h"

#include <vector>

using D2RAccess::UpdatePace;
using Why = UpdatePace::Why;

namespace {
struct Game {
	UpdatePace pace;
	uint64_t now = 1000, place = 0;
	std::vector<UpdatePace::Line> Play(uint64_t ms, uint64_t each) {
		std::vector<UpdatePace::Line> lines;
		for (const uint64_t end = now + ms; now < end;) {
			now += each;
			if (const auto line = pace.Next(place, now)) lines.push_back(*line);
		}
		return lines;
	}
};

void AtOnePace(uint64_t each) {
	Game game;
	const auto title = game.Play(60'000, each);
	Check(title.size() == 1 && title[0].why == Why::First && title[0].longest == each, "a minute at one pace is one line");
	Check(title[0].tenths >= 10000 / each - 2 && title[0].tenths <= 10000 / each + 2, "with the updates of a second");
	game.place = 1;
	game.now += 1500; // the loading
	const auto camp = game.Play(60'000, each);
	Check(camp.size() == 1 && camp[0].why == Why::Area && camp[0].longest == each, "each area has its line, and the loading is not in it");
	game.place = 0;
	Check(game.Play(60'000, each).empty(), "between two acts there is no area to tell of");
	game.place = 1;
	Check(game.Play(60'000, each).empty(), "nor is the same one new");
	game.place = 2;
	Check(game.Play(60'000, each).size() == 1, "the next one is");
}

void AnotherPace() {
	Game game;
	game.place = 1;
	(void)game.Play(10'000, 16);
	Check(game.Play(60'000, 20).empty(), "a little slower is no news");
	const auto slow = game.Play(60'000, 143);
	Check(!slow.empty() && slow.size() <= 2 && slow[0].why == Why::Changed && slow.back().tenths <= 71, "the display going off is, and is told once it is so");
	const auto fast = game.Play(60'000, 16);
	Check(!fast.empty() && fast.size() <= 2 && fast.back().tenths >= 600, "as is its coming back");
}
}

int main() {
	for (const uint64_t each : {7u, 16u, 143u}) AtOnePace(each);
	AnotherPace();
	Passed();
}
