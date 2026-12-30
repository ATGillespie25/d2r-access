#include "menu_order.h"
#include "test_support.h"

using namespace D2RAccess;
using MenuOrder::Id;
using MenuOrder::Key;
using MenuOrder::List;
using MenuOrder::Memory;
using MenuOrder::Outcome;

int main() {
	const std::vector<List> menu{{.id = 1, .stops = {11, 12, 13}, .opens = 12}, {.id = 2}, {.id = 3, .stops = {31, 32}}};
	{
		// Ends: round with wrapping, read again without, and a held key stops at both.
		Memory memory;
		auto move = MenuOrder::Press(menu, 11, Key::Up, {.wrap = true}, memory);
		Check(move.outcome == Outcome::Moved && move.to == 13, "Up from the first goes to the last");
		move = MenuOrder::Press(menu, 11, Key::Up, {.wrap = false}, memory);
		Check(move.outcome == Outcome::Stays && move.to == 11, "without wrapping it stays and is read again");
		for (const bool wrap : {true, false}) {
			move = MenuOrder::Press(menu, 13, Key::Down, {.wrap = wrap, .held = true}, memory);
			Check(move.outcome == Outcome::Silent && move.to == 13, "a held arrow stops at the end and says nothing");
		}
		Check(MenuOrder::Press(menu, 11, Key::Down, {.held = true}, memory).outcome == Outcome::Moved, "a held arrow walks within the list");
		Check(MenuOrder::Press(menu, 31, Key::Right, {.held = true}, memory).outcome == Outcome::Silent, "a held Right stops at the last list");
		Check(MenuOrder::Press(menu, 11, Key::Last, {}, memory).to == 13, "End is the last of the list");
		Check(MenuOrder::Press(menu, 13, Key::Last, {}, memory).outcome == Outcome::Stays, "and says it again there");
	}
	{
		Memory memory;
		Check(memory.Entrance(menu) == 12, "a menu is entered on its first list, where that opens");
		auto move = MenuOrder::Press(menu, 13, Key::NextList, {}, memory);
		Check(move.to == 31, "an empty list is passed over");
		move = MenuOrder::Press(menu, 32, Key::Right, {}, memory);
		Check(move.to == 13, "a list is come back to on the stop left, round the ring");
		Check(MenuOrder::Press(menu, 12345, Key::Down, {}, memory).to == 13, "from no stop a key enters the menu, on the list last stood in");
		const auto where = MenuOrder::Find(menu, 12);
		Check(where && where->list == 0 && where->stop == 1 && where->count == 3, "a stop knows its place");
	}
	{
		// On a screen with values Left and Right change them and nothing else.
		Memory memory;
		for (const Key key : {Key::Left, Key::Right}) {
			const auto move = MenuOrder::Press(menu, 11, key, {.values = true}, memory);
			Check(move.outcome == Outcome::Value && move.to == 11, "Left and Right are the value's");
		}
		Check(MenuOrder::Press(menu, 11, Key::NextList, {.values = true}, memory).to == 31, "Tab still goes to the next list");
	}
	{
		const std::vector<List> one{{.id = 1, .stops = {11, 12, 13}}};
		Memory memory;
		for (const Key key : {Key::NextList, Key::Right}) Check(MenuOrder::Press(one, 11, key, {}, memory).to == 12, "with one list Tab and Right are Down");
	}
	{
		// A list is come back to on the same stop, wherever that stands now. One that is gone gives its place to the next.
		Memory memory;
		memory.Stand(menu, 12);
		const std::vector<List> more{{.id = 1, .stops = {10, 11, 12, 13}}};
		Check(memory.Entrance(more) == 12, "a stop added above does not move what was left");
		memory.Stand(menu, 13);
		const std::vector<List> fewer{{.id = 1, .stops = {11, 12}}};
		Check(memory.Entrance(fewer) == 12, "the successor, or the last");
	}
	{
		// A dialog over the menu has lists of its own: moving there does not change which of the menu's was last.
		const std::vector<List> dialog{{.id = 9, .stops = {91, 92}}};
		Memory memory;
		(void)MenuOrder::Press(menu, 31, Key::Down, {}, memory);
		(void)MenuOrder::Press(dialog, 91, Key::Down, {}, memory);
		Check(memory.Entrance(menu) == 32, "the menu under it is come back to where it was left");
		memory.Forget(3);
		Check(memory.Entrance(menu) == 12, "a list forgotten was never stood in");
	}
	{
		// A list behind a tab is stopped at, whether or not its stops are known.
		const std::vector<List> tabs{{.id = 1, .stops = {11}}, {.id = 2, .shown = false}, {.id = 3, .stops = {31}, .shown = false}};
		Memory memory;
		auto move = MenuOrder::Press(tabs, 11, Key::NextList, {}, memory);
		Check(move.outcome == Outcome::Turn && move.list == 2 && move.to == 11, "to be opened first, with the cursor where it was");
		move = MenuOrder::Press(tabs, 11, Key::PreviousList, {}, memory);
		Check(move.outcome == Outcome::Turn && move.list == 3, "either way");
	}
	{
		Check(MenuOrder::Next(2, 3, 1, true).at == 0 && MenuOrder::Next(2, 3, 1, true).past, "a step round an end");
		Check(MenuOrder::Next(2, 3, 1, false).at == 2 && MenuOrder::Next(2, 3, 1, false).past, "a step stopped by one");
		Check(MenuOrder::Next(1, 3, -1, true).at == 0 && !MenuOrder::Next(1, 3, -1, true).past, "a step inside");
		Check(MenuOrder::Next(0, 0, 1, true).at == 0, "and none with nothing there");
	}
	Passed();
}
