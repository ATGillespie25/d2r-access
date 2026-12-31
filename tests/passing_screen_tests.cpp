#include "passing_screen.h"
#include "test_support.h"

using namespace D2RAccess::PassingScreen;

int main() {
	Watch watch;
	Check(watch.Note("TitleScreenPanel", 1000) == Watch::Word::Read, "any other panel is read as it comes");
	Check(watch.Note(Panel, 1040) == Watch::Word::Wait, "the game's box is not, at first");
	Check(watch.Waits(1040) && !watch.Waits(1040 + StaysMs), "while it may yet stay, its words are owed");
	Check(watch.Note("MainMenuPanel", 1058) == Watch::Word::Passed && watch.Note("MainMenuPanel", 1060) == Watch::Word::Read, "gone at once, it is passed over once");
	Check(watch.Note(Panel, 2000) == Watch::Word::Wait && watch.Note(Panel, 1999 + StaysMs) == Watch::Word::Wait
		&& watch.Note(Panel, 2000 + StaysMs) == Watch::Word::Read, "one that stays is read");
	Check(watch.Note("", 9000) == Watch::Word::Read, "and was not passed over");
	Check(watch.Note(Panel, 9100) == Watch::Word::Wait, "the next one starts over");
	Passed();
}
