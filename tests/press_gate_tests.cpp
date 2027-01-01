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
