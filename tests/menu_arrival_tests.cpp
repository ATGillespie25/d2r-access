#include "menu_arrival.h"
#include "test_support.h"

using namespace D2RAccess::MenuArrival;

int main() {
	// The two orders of 2026-12-29: 17:01:27 the list with the links, 17:05:44 the links first.
	constexpr std::string_view Links = "MainMenuPanel MainMenuLinks ";
	constexpr std::string_view Whole = "MainMenuPanel MainMenuButtonRibbon CharacterSelectPanel MainMenuLinks ";
	Check(Partial(Links) && Partial("MainMenuPanel ") && Partial("MainMenuPanel"), "the links without the list are half a menu");
	Check(!Partial(Whole) && !Partial("MainMenuPanel CharacterCreatePanel "), "with the list, or the making of a character, it is whole");
	Check(!Partial("") && !Partial("ConfirmationModal ") && !Partial("InventoryPanel "), "and nothing else is waited for");

	Wait wait;
	Check(!wait.Feed(1000, Whole, false), "the list there from the first: the cursor lands at once");

	wait = {};
	Check(wait.Feed(1000, Links, false) && wait.Feed(1050, Links, false), "the links first: it lands on no link");
	Check(!wait.Feed(1100, Whole, false), "and lands as the list comes");
	Check(wait.Feed(90000, Links, false) && wait.Feed(91250, Links, false) && !wait.Feed(91300, Whole, false), "again after a game, 1.25 s apart");

	wait = {};
	(void)wait.Feed(1000, Links, false);
	Check(wait.End(), "an arrow ends the wait");
	Check(!wait.Feed(1050, Links, true) && !wait.Feed(1100, Links, false), "and it is not taken up again");
	Check(!wait.End(), "a second arrow is a step like any other");

	wait = {};
	Check(!wait.Feed(1000, Links, true), "a cursor the player has moved waits for nothing");

	wait = {};
	Check(wait.Feed(1000, Links, false) && !wait.Feed(1000 + MostMs, Links, false) && !wait.Feed(1001 + MostMs, Links, false), "a list that never comes is not waited for for ever");
	Passed();
}
