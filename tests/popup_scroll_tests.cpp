#include "popup_scroll.h"
#include "test_support.h"

using D2RAccess::InputDirection::Vertical;
using D2RAccess::PopupScroll::Tracker;

int main() {
	using D2RAccess::PopupScroll::SlotOf;
	Check(SlotOf("ListItem0") == 0 && SlotOf("ListItem12") == 12, "a row's name carries its slot");
	Check(!SlotOf("ListItem") && !SlotOf("ListItem-1") && !SlotOf("ListItem3b") && !SlotOf("ItemTemplate"), "any other name carries none");
	{
		Tracker list;
		Check(list.Option(2, 20, Vertical::None, 5) == 2, "a popup opens unscrolled, whatever was pressed before it");
		Check(list.Option(3, 20, Vertical::Down, 1) == 3, "a press the highlight followed scrolled nothing");
		Check(list.Option(3, 20, Vertical::Down, 1) == 4, "a press under a still highlight scrolled the list a row");
		Check(list.Option(4, 20, Vertical::Down, 3) == 7, "of three presses the one the highlight took is not a scroll");
		Check(list.Option(4, 20, Vertical::Up, 1) == 6, "up scrolls back");
		Check(list.Option(4, 20, Vertical::None, 2) == 6, "presses of no known direction scroll nothing");
	}
	{
		Tracker list;
		(void)list.Option(12, 20, Vertical::None, 0);
		Check(list.Option(12, 20, Vertical::Down, 50) == 19, "the list never scrolls past its last option");
		Check(list.Option(0, 20, Vertical::Down, 1) == 0, "down to a higher row wrapped to the first option");
		Check(list.Option(12, 20, Vertical::Up, 1) == 19, "up to a lower row wrapped to the last option");
		Check(list.Option(12, 20, Vertical::Up, 50) == 12, "nor back past its first");
	}
	{
		Tracker list;
		(void)list.Option(0, std::nullopt, Vertical::None, 0);
		Check(list.Option(12, std::nullopt, Vertical::Up, 1) == 12, "a wrap to the end of a list of unknown length scrolls nothing");
		Check(list.Option(12, std::nullopt, Vertical::Down, 30) == 42, "and nothing bounds it");
	}
	Passed();
	return 0;
}
