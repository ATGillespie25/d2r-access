#include "screen_change.h"
#include "test_support.h"

using namespace D2RAccess::ScreenChange;

int main() {
	Watch watch;
	Check(watch.Note("ToFrontEnd", 1000) == Word::None && watch.Note("ToCharacterCreate", 1000) == Word::None && watch.Note("ToExit", 1000) == Word::None,
		"a screen that names itself is not announced by its internal name");
	Check(watch.Note("ToSomethingNew", 1000) == Word::None, "nor is one nobody has met");
	Check(watch.Note("ToGame", 2000) == Word::Loading, "a game loads for seconds before its area is named");
	Check(watch.Note("ToGame", 2010) == Word::None && watch.Note("ToGame", 2010) == Word::None, "sent three times over, it is said once");
	Check(watch.Note("ToFrontEnd", 2500) == Word::None && watch.Note("ToGame", 2600) == Word::Loading, "left and joined again, it is said again");
	Check(watch.Note("ToGame", 2600 + RepeatMs) == Word::Loading, "and the next game's is its own");
	Passed();
}
