#include "slow_game.h"
#include "test_support.h"

using D2RAccess::AnswerWait;
using Given = AnswerWait::Given;

namespace {
constexpr uint64_t GuestMs = 700, Never = 0;

// How long until the wait is over, `Never` within 10 s.
uint64_t Over(SlowGame game, Given given, bool known = false) {
	AnswerWait wait;
	const uint64_t from = game.ms;
	wait.Start(given, game.Now());
	while (game.ms - from < 10'000) if (wait.Over(game.Next(), GuestMs, known)) return game.ms - from;
	return Never;
}

void Host() {
	const uint64_t order = Over({}, Given::Order), click = Over({}, Given::Click);
	Check(order && order <= 100, "a host's order has its refusal within a turn and a few updates");
	Check(click >= order && click <= 120, "a click, a little later, as the game has to see it first");
	Check(Over({.turnMs = 900}, Given::Order) > 900, "a slow server is waited for, past a guest's time");
	const uint64_t stuck = Over({.turning = false}, Given::Order);
	Check(stuck >= AnswerWait::NoTurnsMs && stuck < AnswerWait::NoTurnsMs + 50, "one that makes no turns still ends the wait, late");
}

void Turns() {
	SlowGame game{.turnMs = 100'000};
	AnswerWait wait;
	wait.Start(Given::Click, game.Now());
	++game.turns;
	for (int i = 0; i < 20; ++i) Check(!wait.Over(game.Next(), GuestMs), "a turn over before the game had the click tells nothing");
	++game.turns;
	Check(!wait.Over(game.Next(), GuestMs), "a turn means handled, and the outcome is still to be shown");
	Check(!wait.Over(game.Next(), GuestMs) && wait.Over(game.Next(), GuestMs), "two updates later there is none");
}

void Screens() {
	for (const uint64_t frame : {4, 7, 16, 33, 143}) {
		SlowGame game{.frameMs = frame};
		AnswerWait wait;
		const uint64_t from = game.ms;
		wait.Start(Given::Click, game.Now());
		unsigned looks = 1;
		while (!wait.Over(game.Next(), GuestMs)) ++looks;
		Check(looks > AnswerWait::ClickLooks + AnswerWait::ShownLooks && game.ms - from >= AnswerWait::ClickMs + AnswerWait::ShownMs,
			"no screen is so fast or so slow that the game had no time or no update to show it");
	}
	Check(Over({.frameMs = 300, .host = false}, Given::Click) > 4 * 300, "a guest's time doesn't end before the game was looked at often enough");
}

void Guest() {
	const uint64_t waited = Over({.host = false}, Given::Order);
	Check(waited >= GuestMs && waited < GuestMs + 20, "a guest sees no turns and waits its time");
	const uint64_t known = Over({.host = false}, Given::Click, true);
	Check(known && known <= 100, "but not for an order that is known not to be sent");
}
}

int main() {
	Host();
	Turns();
	Screens();
	Guest();
	Passed();
}
