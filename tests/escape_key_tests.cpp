#include "escape_key.h"
#include "test_support.h"

using D2RAccess::EscapeKey::Keeper;

int main() {
	Keeper keeper;
	auto verdict = keeper.Feed(false, true, false);
	Check(!verdict.keep && !verdict.shut && !keeper.Feed(false, false, false).keep, "with no list open Escape is the game's, down and up");
	verdict = keeper.Feed(true, true, false);
	Check(verdict.keep && verdict.shut, "over the list it shuts it, and the game hears nothing");
	verdict = keeper.Feed(true, true, true);
	Check(verdict.keep && !verdict.shut, "held, it asks once");
	Check(keeper.Feed(false, true, true).keep, "held on after the list has shut, it does not open the pause menu");
	verdict = keeper.Feed(false, false, false);
	Check(verdict.keep && !verdict.shut, "its coming up is kept too");
	Check(!keeper.Feed(false, true, false).keep, "the next press is the game's");
	Check(!keeper.Feed(true, true, true).keep, "a press begun before the list opened stays the game's");
	Passed();
}
