#include "steer_keys.h"
#include "test_support.h"

using namespace D2RAccess::SteerKeys;

int main() {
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
