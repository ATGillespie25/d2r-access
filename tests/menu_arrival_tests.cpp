#include "menu_arrival.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess::MenuArrival;

int main() {
	// The two orders of 2026-12-29: 17:01:27 the list with the links, 17:05:44 the links first.
	constexpr std::string_view Links = "MainMenuPanel MainMenuLinks ";
	constexpr std::string_view Whole = "MainMenuPanel MainMenuButtonRibbon CharacterSelectPanel MainMenuLinks ";
	Check(Partial(Links) && Partial("MainMenuPanel ") && Partial("MainMenuPanel"), "the links without the list are half a menu");
	Check(!Partial(Whole) && !Partial("MainMenuPanel CharacterCreatePanel "), "with the list, or the making of a character, it is whole");
	Check(!Partial("") && !Partial("ConfirmationModal ") && !Partial("InventoryPanel "), "and nothing else is waited for");
	using Panels = std::vector<std::string>;
	Check(Loads(Panels{"MainMenuPanel", "MainMenuLoadingPanel", "MainMenuLinks"}) && !Loads(Panels{"MainMenuPanel", "MainMenuLinks"}), "the game says that the rest is on its way");

	Wait wait;
	Check(!wait.Feed(Whole, false, false), "the list there from the first: the cursor lands at once");

	wait = {};
	int looks = 0;
	while (looks < 1000 && wait.Feed(Links, true, false)) ++looks;
	Check(looks == 1000, "the links first: it lands on no link, however long the list takes (9 s, 2026-12-30)");
	Check(!wait.Feed(Whole, false, false), "and lands as the list comes");
	Check(wait.Feed(Links, true, false) && !wait.Feed(Whole, false, false), "again after a game");
	Check(!wait.Feed(Links, false, false), "with nothing on its way it lands on what there is");

	wait = {};
	(void)wait.Feed(Links, true, false);
	Check(wait.End(), "an arrow ends the wait");
	Check(!wait.Feed(Links, true, true) && !wait.Feed(Links, true, false), "and it is not taken up again");
	Check(!wait.End(), "a second arrow is a step like any other");

	wait = {};
	Check(!wait.Feed(Links, true, true), "a cursor the player has moved waits for nothing");
	Passed();
}
