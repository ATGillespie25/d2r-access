#include "said_once.h"
#include "test_support.h"

using namespace D2RAccess::SaidOnce;

int main() {
	Check(Leads("Druid", "Druid") && Leads("Return to Game, button", "Return to Game") && Leads("Fire Bolt. Assigned to Q", "Fire Bolt"),
		"a name, or a name with its role, is that name");
	Check(!Leads("Fire Bolts", "Fire Bolt") && !Leads("Ice Bolt", "Fire Bolt") && !Leads("Druid", ""), "the beginning of another word is not, nor is nothing");
	Check(Leads("trialsorc, Level 3 Sorceress", "trialsorc. Level 3 Sorceress") && Leads("trialsorc.\r\nLevel 3", "trialsorc, Level 3")
		&& Leads("Create.", "Create"), "the same row joined another way is the same row");
	Check(!Leads("trialsorc, Level 30", "trialsorc. Level 3") && !Leads("trialsorcLevel 3", "trialsorc. Level 3") && !Leads("trial", "trialsorc")
		&& !Leads(", ", ". "), "but its words must be the same, and be words");
	Check(Covers("Druid", 1000, "Druid", 1000) && Covers("Druid", 1000, "Druid", 1000 + WindowMs), "said just now, it is left out");
	Check(!Covers("Druid", 1000, "Druid", 1001 + WindowMs), "a while later it is news again");
	Check(!Covers("", 0, "Druid", 100) && !Covers("Druid", 1000, "Paladin", 1000), "nothing said, or another name, covers nothing");
	const Answer scroll{"Scroll of Town Portal", 1000}, other{"In hand", 1000};
	Check(Named(Arrival::Stayed, other, scroll, "Scroll of Town Portal", 1100), "an item laid down under the cursor was named by the focus's readout");
	Check(!Named(Arrival::Step, other, scroll, "Scroll of Town Portal", 1100) && !Named(Arrival::Stayed, other, scroll, "Row 1, column 2", 1100),
		"one the cursor has moved to is not, nor is another name");
	Check(Named(Arrival::Entered, scroll, other, "Scroll of Town Portal", 1100) && !Named(Arrival::Stayed, scroll, other, "Scroll of Town Portal", 1100),
		"the answer counts on entering a menu, not where the cursor stayed");
	const Answer said{"trialsorc, Level 3 Sorceress", 1000};
	const char* row = "trialsorc. Level 3 Sorceress";
	Check(Named(Arrival::Returned, said, other, row, 1120), "a box closing over a place already named does not name it again");
	Check(Named(Arrival::Entered, said, other, row, 1120), "nor does the menu opening on it");
	Check(!Named(Arrival::Step, said, said, row, 1120), "a step of the player's always names its place");
	Check(!Named(Arrival::Returned, said, other, "Create", 1120) && !Named(Arrival::Returned, said, other, row, 1001 + WindowMs),
		"nor is a place left out that nobody named, or that was named a while ago");
	const Answer opened{"Akara. talk", 1000};
	Check(Named(Arrival::Entered, opened, other, "talk", 1116), "a menu's first choice said after its title is not said again");
	Check(!Named(Arrival::Step, opened, other, "talk", 1116) && !Named(Arrival::Entered, opened, other, "talk", 1001 + WindowMs),
		"a step to it names it, and so does a later look");
	Check(!Closes("Akara. small talk", "talk") && !Closes("Dead, Fallen", "Fallen") && !Closes("talk", "talk"), "only a part of its own counts");
	Check(WithoutHeading("Hardcore\r\n\r\nIf a hardcore character dies", "Hardcore") == "If a hardcore character dies", "a tooltip loses the heading that repeats the name");
	Check(WithoutHeading("Hardcore characters die", "Hardcore") == "Hardcore characters die", "a sentence that begins with it stays whole");
	Check(WithoutHeading("Learn More", "Shop") == "Learn More" && WithoutHeading("Shop", "Shop").empty(), "another text stays, a mere repeat goes");
	Passed();
}
