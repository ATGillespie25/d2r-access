// How long a menu waits for what a click or the wheel changes (menu_answer.h).
#include "menu_answer.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess::MenuAnswer;

namespace {
// How many updates until the look-out ends, `ms` apart, with no click under way.
int Updates(Lookout& lookout, uint64_t& now, uint64_t ms, bool open = false) {
	int updates = 0;
	while (lookout.On() && updates < 1000) { lookout.Tick(false, open, now += ms); ++updates; }
	return updates;
}
}

int main() {
	uint64_t now = 1000;
	for (const uint64_t ms : {7, 17, 33, 142, 900}) {
		const std::string at = ", " + std::to_string(ms) + " ms between updates";
		Lookout lookout;
		Check(!lookout.On() && !lookout.Blind(), "nothing is looked out for unasked");
		lookout.Begin(now);
		for (int i = 0; i < 100; ++i) lookout.Tick(true, false, now += ms);
		Check(lookout.On() && !lookout.Blind(), "a click that takes long isn't given up" + at);
		const uint64_t began = now;
		const int updates = Updates(lookout, now, ms);
		Check(updates >= Lookout::Updates && now - began >= Lookout::LookMs, "once it is through the menu is looked at for updates and time" + at);
		Check(updates == Lookout::Updates || now - began < Lookout::LookMs + ms, "and no longer than the later of them" + at);

		lookout.Begin(now, "PlayerInventory");
		lookout.Tick(true, false, now += ms);
		Check(lookout.Blind(), "with a window to come nothing is looked at" + at);
		lookout.Tick(false, false, now += ms);
		Check(lookout.Blind(), "nor between the window that closes and the one that opens" + at);
		lookout.Tick(false, true, now += ms);
		Check(lookout.On() && !lookout.Blind(), "and it is as soon as that is there" + at);
		Check(Updates(lookout, now, ms, true) >= Lookout::Updates, "for as long again" + at);

		lookout.Begin(now, "PlayerInventory");
		(void)Updates(lookout, now, ms);
		Check(!lookout.On() && !lookout.Blind(), "a window that never opens is not waited for for ever" + at);
		lookout.Begin(now, "PlayerInventory");
		lookout.Begin(now);
		Check(lookout.On() && !lookout.Blind(), "the newest click is the one that counts" + at);
		lookout.End();
		Check(!lookout.On(), "it ends with the menu" + at);

		using Answer = ListTurn::Answer;
		ListTurn turn;
		turn.Begin("40", now);
		Check(turn.Look("40", now += ms) == Answer::Waits, "a list that has yet to move is waited for" + at);
		Check(turn.Look("10", now += ms) == Answer::Waits && turn.Look("10", now += ms) == Answer::Moved, "one that has moved is taken once it stands" + at);
		turn.Begin("40", now);
		Check(turn.Look("30", now += ms) == Answer::Waits && turn.Look("20", now += ms) == Answer::Waits && turn.Look("10", now += ms) == Answer::Waits
			&& turn.Look("10", now += ms) == Answer::Moved, "and not while it glides" + at);
		turn.Begin("10", now);
		const uint64_t turned = now;
		int looks = 1;
		Answer answer;
		while ((answer = turn.Look("10", now += ms)) == Answer::Waits) ++looks;
		Check(answer == Answer::Ended && looks >= ListTurn::Updates && now - turned >= ListTurn::EndMs, "one that never moves has ended, after updates and time" + at);
		turn.Begin("0", now);
		int row = 0;
		while ((answer = turn.Look(std::to_string(++row), now += ms)) == Answer::Waits && row < 1000) {}
		Check(answer == Answer::Moved && row < 1000, "one that never stands is not waited for for ever" + at);
	}
	Passed();
}
