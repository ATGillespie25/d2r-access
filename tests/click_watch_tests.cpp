#include "click_watch.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::ClickWatch;

namespace {
constexpr uint32_t Monster = 1, Object = 2, Item = 4, Tile = 5;
constexpr uint64_t Frame = 16;

struct Played {
	Watch watch;
	Sight sight{.ms = 1000};
	Event last = Event::Nothing;
	Played() { watch.Press(sight.ms); }
	// Until something is told, or `ms` are over.
	Event Run(uint64_t ms) {
		for (uint64_t passed = 0; passed < ms; passed += Frame) {
			sight.ms += Frame;
			if ((last = watch.Tick(sight)) != Event::Nothing) return last;
		}
		return Event::Nothing;
	}
};

void Commands() {
	Check(Answers(0x41, 2, 7, Object, 7, false) && Answers(0x40, 5, 7, Tile, 7, false) && Answers(0x16, 4, 7, Item, 7, false) && Answers(0x2F, 1, 7, Monster, 7, false),
		"a use of the thing clicked on is the click's");
	Check(!Answers(0x41, 2, 8, Object, 7, false) && !Answers(0x02, 2, 7, Object, 7, false), "another thing's is not, nor the walk to it");
	Check(Answers(0x06, 2, 7, Object, 7, false), "a barrel may be struck");
	Check(Answers(0x05, 4000, 5000, Monster, 7, true) && Answers(0x06, 1, 7, Monster, 7, true) && !Answers(0x02, 1, 7, Monster, 7, true),
		"an enemy's is any skill, to it or to its cell, and no walk");
}

void Button() {
	Played p;
	Check(p.watch.Down() && !p.watch.DueUp(p.sight.ms) && p.watch.DueUp(p.sight.ms + HoldMs), "the button is held for a moment");
	p.sight.sent = true;
	Check(p.Run(Frame) == Event::Sent && !p.watch.Active() && p.watch.Down(), "a use sent at once leaves it down");
	p.watch.LetUp();
	Check(!p.watch.Down() && !p.watch.DueUp(p.sight.ms + HoldMs), "until it is let go of, once");
	Check(p.Run(500) == Event::Nothing, "and a click that is over tells no more");
}

void Walks() {
	Played p;
	p.sight.pending = Pending::Ours;
	Check(p.Run(4000) == Event::Nothing && p.watch.Walked(), "a walk up is waited for");
	p.sight.sent = true;
	Check(p.Run(Frame) == Event::Sent, "to the use it ends in");

	Played long_;
	long_.sight.pending = Pending::Ours;
	Check(long_.Run(LongestMs + 1000) == Event::Stuck && long_.sight.ms - 1000 >= LongestMs, "but not for ever");

	Played stuck;
	stuck.sight.pending = Pending::Ours;
	stuck.sight.still = true;
	Check(stuck.Run(StuckMs - 2 * Frame) == Event::Nothing && stuck.Run(100) == Event::Stuck, "nor while the character stands there");

	Played other;
	other.sight.pending = Pending::Ours;
	(void)other.Run(200);
	other.sight.pending = Pending::Other;
	Check(other.Run(Frame) == Event::TookOver, "a click on something else, by hand, ends it");
}

void Refused() {
	Played p;
	Check(p.Run(DropMs + Frame) == Event::Dropped && !p.watch.Walked(), "with nothing sent and nothing waiting the game let the click go");
	Played after;
	after.sight.pending = Pending::Ours;
	(void)after.Run(500);
	after.sight.pending = Pending::None;
	Check(after.Run(DropMs - 2 * Frame) == Event::Nothing, "the use waits for no walk for a frame or two");
	Check(after.Run(100) == Event::Dropped && after.watch.Walked(), "after that the game gave the walk up");
}

void Again() {
	Played p;
	p.sight.pending = Pending::Ours;
	(void)p.Run(1000);
	p.watch.LetUp();
	p.watch.Press(p.sight.ms);
	Check(p.watch.Down() && p.watch.Active() && p.watch.Since(p.sight.ms) == 0, "a second click begins the wait anew");
	p.watch.Stop();
	Check(!p.watch.Active() && p.watch.Down(), "one taken over still has its button to let go of");
}
}

int main() {
	Commands();
	Button();
	Walks();
	Refused();
	Again();
	Passed();
}
