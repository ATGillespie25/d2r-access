#include "press_gate.h"
#include "test_support.h"

using namespace D2RAccess;

int main() {
	PressGate::Presses keys;
	Check(keys.Take(2), "a key's first press is anew");
	Check(!keys.Take(2), "its repeat while held is not");
	Check(keys.Take(3), "another key's press is anew meanwhile");
	keys.LetGo(2);
	Check(keys.Take(2), "after it came up the next press is anew, however soon");

	// Bound to another key, with its coming up never reported.
	PressGate::Bound<2> bound;
	PressGate::Presses lost;
	bool down = true;
	const auto look = [&] { bound.Look([&](uint32_t key) { return key == 'X' && down; }, [&](size_t use) { lost.LetGo(static_cast<unsigned>(use)); }); };
	bound.Took(1, 'X');
	Check(lost.Take(1), "the first press of a key bound anew goes");
	look();
	Check(!lost.Take(1), "held, it is not anew");
	down = false; look(); down = true;
	Check(lost.Take(1), "seen up it is, though nobody reported it");

	using PressGate::Before;
	using PressGate::NotYet;
	Check(!NotYet({}), "a press on a button goes");
	Check(NotYet({.underWay = true}), "not while the last press's click on this place goes");
	Check(NotYet({.onItem = true, .owed = true}), "not on an item while an item's outcome is to be told");
	Check(!NotYet({.owed = true}), "a button doesn't wait for an item's outcome");
	Check(NotYet({.followUp = true, .another = true}), "not on an item that came to the cursor unnamed");
	Check(!NotYet({.followUp = true, .another = true, .named = true}), "one that has been named goes");
	Check(!NotYet({.followUp = true}), "the same item goes again");
	Check(!NotYet({.another = true}), "a key that moved the cursor chose what is there");

	Passed();
	return 0;
}
