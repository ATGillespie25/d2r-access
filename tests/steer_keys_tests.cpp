#include "steer_keys.h"
#include "test_support.h"

using namespace D2RAccess::SteerKeys;

namespace {
// An arrow pressed in a menu moves its cursor. Held on while the menu closes, it must not walk.
void PressedOutOfPlay() {
	using Arrows = D2RAccess::DirectionFrame::Arrows;
	ArrowGate gate;
	Check(gate.Pass({.up = true}, true).up, "an arrow pressed in play counts");
	Check(!gate.Pass({.up = true}, false).up && !gate.Pass({.up = true, .right = true}, false).right, "in a menu none does");
	const Arrows back = gate.Pass({.up = true, .right = true}, true);
	Check(back.up && !back.right, "back in play the one held since before goes on, and the one pressed there does not");
	Check(!gate.Pass({.right = true}, true).right, "however long it is held");
	Check(!gate.Pass({}, true).right && gate.Pass({.right = true}, true).right, "until it is pressed again");
	(void)gate.Pass({.right = true, .left = true}, false);
	(void)gate.Pass({.right = true}, false);
	Check(gate.Pass({.right = true, .left = true}, true).left, "one let go of in the menu is free again");
}
}

int main() {
	PressedOutOfPlay();
	{
		Held keys;
		keys.Update({}, {});
		Check(keys.Current() == Key::None, "nothing held, nobody has the character");
		keys.Update({.toward = true}, {.toward = true});
		Check(keys.Current() == Key::Toward, "a key held has it");
		keys.Update({.toward = true, .away = true}, {.away = true});
		Check(keys.Current() == Key::Away, "the last pressed wins");
		keys.Update({.arrows = true, .toward = true, .away = true}, {.arrows = true});
		Check(keys.Current() == Key::Arrows, "the arrows as well");
		keys.Update({.toward = true, .away = true}, {});
		Check(keys.Current() == Key::Away, "come up, the one before resumes");
		keys.Update({.toward = true}, {});
		Check(keys.Current() == Key::Toward, "and the one before that");
		keys.Update({}, {});
		Check(keys.Current() == Key::None, "all up, nobody has it");
	}
	{
		Held keys;
		keys.Update({.toward = true}, {.toward = true});
		keys.Update({.arrows = true, .toward = true}, {.arrows = true});
		keys.Update({.arrows = true}, {});
		Check(keys.Current() == Key::Arrows, "one that comes up underneath changes nothing");
		keys.Update({}, {});
		Check(keys.Current() == Key::None, "and does not resume");
	}
	{
		Held keys;
		keys.Update({.arrows = true}, {.arrows = true});
		keys.Update({.arrows = true, .away = true}, {.away = true});
		keys.Update({.arrows = true, .away = true}, {.arrows = true});
		Check(keys.Current() == Key::Arrows, "a second arrow pressed takes the character back");
	}
	{
		Held keys;
		keys.Update({}, {.away = true});
		Check(keys.Current() == Key::Away, "a tap between two updates has it for one");
		keys.Update({}, {});
		Check(keys.Current() == Key::None, "and no longer");
		keys.Update({.arrows = true, .toward = true, .away = true}, {.arrows = true, .toward = true, .away = true});
		Check(keys.Current() == Key::Arrows, "pressed all at once, the arrows win");
		keys.Update({.toward = true, .away = true}, {});
		Check(keys.Current() == Key::Away, "then S");
	}
	{
		Held keys;
		keys.Update({.toward = true, .away = true}, {.toward = true, .away = true});
		keys.Drop();
		keys.Update({.toward = true, .away = true}, {});
		Check(keys.Current() == Key::None, "after the stop key a held key does nothing");
		keys.Update({.toward = true, .away = true}, {.toward = true});
		Check(keys.Current() == Key::Toward, "until it is pressed again");
	}
	{
		using Step = Arrival::Step;
		Arrival arrival;
		Check(arrival.Look(10, 3) == Step::Walk && arrival.Look(3, 3) == Step::Arrived, "it is there within reach");
		Check(arrival.Look(4.5, 3) == Step::Stay, "a step of the other does not set it going");
		Check(arrival.Look(5.5, 3) == Step::Walk && arrival.Look(4, 3) == Step::Walk, "farther off it is followed, all the way");
		Check(arrival.Look(2, 3) == Step::Stay, "and the next arrival is not told again");
	}
	Passed();
}
