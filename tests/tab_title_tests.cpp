#include "tab_title.h"
#include "test_support.h"

using namespace D2RAccess;

int main() {
	{
		TabTitle::Tracker title;
		std::string text = "Inventory. Belt";
		Check(!title.Behind(text, "1", 5000), "with no title said nothing queues");
		Check(text == "Inventory. Belt", "a readout behind no title is left whole");
	}
	{
		TabTitle::Tracker title;
		title.Said("Inventory", 1000);
		std::string text = "Inventory. Belt. Empty";
		Check(title.Behind(text, "1", 1350), "the first readout after a title queues behind it");
		Check(text == "Belt. Empty", "it does not begin by saying the title again");
		text = "Inventory";
		Check(title.Behind(text, "1", 1700), "what follows on the same focus queues too");
		Check(text == "Inventory", "a readout that is the title alone is left whole");
		text = "Row 1";
		Check(!title.Behind(text, "2", 1750), "another focus cuts the title off");
		Check(!title.Behind(text, "1", 1800), "once cut off, the title holds nothing back");
	}
	{
		TabTitle::Tracker title;
		title.Said("Skill Tree", 1000);
		std::string text = "Howl";
		Check(title.Behind(text, "1", 2499), "a title is still being said for a while");
		title.Said("Skill Tree", 1000);
		Check(!title.Behind(text, "1", 2500), "and then it is over");
		title.Said("Skill Tree", 3000);
		Check(title.Behind(text, "1", 3001), "the next title starts afresh");
		title.Said("Warcries", 3100);
		Check(title.Behind(text, "2", 3200), "a new title takes a new focus behind it");
		title.Reset();
		Check(!title.Behind(text, "2", 3201), "nothing is behind a title after a reset");
	}
	Passed();
	return 0;
}
