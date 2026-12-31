#include "slow_game.h"
#include "swap_answer.h"
#include "test_support.h"

using namespace D2RAccess::SwapAnswer;

namespace {
// The answer to what is owed, with the set in use turning over `after` ms from now, or never at 0.
Answer Until(Watch& watch, SlowGame& game, bool& set, uint64_t after = 0) {
	const uint64_t from = game.ms;
	while (watch.Owes()) {
		const auto clock = game.Next();
		if (after && game.ms - from >= after) { set = !set; after = 0; }
		if (const auto answer = watch.Look(set, clock); answer != Answer::None) return answer;
	}
	return Answer::None;
}

void Host() {
	SlowGame game;
	Watch watch;
	bool set = false;
	Check(watch.Look(set, game.Now()) == Answer::None && !watch.Owes(), "nothing asked, nothing owed");
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set, 16) == Answer::Changed && !watch.Owes(), "the other set in use is the answer");
	const uint64_t from = game.ms;
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set) == Answer::Refused && game.ms - from <= 100, "a swap in a blow is refused within a few updates");
	Check(watch.Look(!set, game.Next()) == Answer::None, "a change after that is the announcement's to tell, and no second answer");
}

void SlowServer() {
	SlowGame game{.turnMs = 1500};
	Watch watch;
	bool set = false;
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set, 1400) == Answer::Changed, "a server that takes longer than a guest's time is not called a refusal");
}

void Guest() {
	Check(!Sends(false, true) && Sends(false, false) && Sends(true, true), "in a blow a guest's swap is not sent, and a host's game is asked");
	SlowGame game{.host = false};
	Watch watch;
	bool set = true;
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set, 400) == Answer::Changed, "a guest's swap may take its way there and back");
	const uint64_t from = game.ms;
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set) == Answer::Refused && game.ms - from >= GuestMs, "and has that long before it was refused");
}

void Twice() {
	SlowGame game{.host = false};
	Watch watch;
	bool set = false;
	watch.Ordered(set, game.Now());
	for (int i = 0; i < 5; ++i) (void)watch.Look(set, game.Next());
	watch.Ordered(set, game.Now());
	Check(Until(watch, game, set, 100) == Answer::Changed && watch.Owes(), "the key pressed twice is owed two answers");
	Check(Until(watch, game, set) == Answer::Refused, "so a refusal of the second is told");
}

void Unreadable() {
	SlowGame game;
	Watch watch;
	watch.Ordered(false, game.Now());
	Check(watch.Look(std::nullopt, game.Next()) == Answer::None && watch.Look(true, game.Next()) == Answer::Changed, "a set that can't be read is no change");
	watch.Ordered(false, game.Now());
	watch.Reset();
	Check(!watch.Owes(), "a reset forgets it");
}
}

int main() {
	Host();
	SlowServer();
	Guest();
	Twice();
	Unreadable();
	Passed();
}
