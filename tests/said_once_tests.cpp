#include "said_once.h"
#include "test_support.h"

using namespace D2RAccess::SaidOnce;

int main() {
	Check(Leads("Druid", "Druid") && Leads("Return to Game, button", "Return to Game") && Leads("Fire Bolt. Assigned to Q", "Fire Bolt"),
		"a name, or a name with its role, is that name");
	Check(!Leads("Fire Bolts", "Fire Bolt") && !Leads("Ice Bolt", "Fire Bolt") && !Leads("Druid", ""), "the beginning of another word is not, nor is nothing");
	Check(Covers("Druid", 1000, "Druid", 1000) && Covers("Druid", 1000, "Druid", 1000 + WindowMs), "said just now, it is left out");
	Check(!Covers("Druid", 1000, "Druid", 1001 + WindowMs), "a while later it is news again");
	Check(!Covers("", 0, "Druid", 100) && !Covers("Druid", 1000, "Paladin", 1000), "nothing said, or another name, covers nothing");
	Check(WithoutHeading("Hardcore\r\n\r\nIf a hardcore character dies", "Hardcore") == "If a hardcore character dies", "a tooltip loses the heading that repeats the name");
	Check(WithoutHeading("Hardcore characters die", "Hardcore") == "Hardcore characters die", "a sentence that begins with it stays whole");
	Check(WithoutHeading("Learn More", "Shop") == "Learn More" && WithoutHeading("Shop", "Shop").empty(), "another text stays, a mere repeat goes");
	Passed();
}
