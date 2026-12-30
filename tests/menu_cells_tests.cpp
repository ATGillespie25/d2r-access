#include "menu_cells.h"
#include "test_support.h"

using namespace D2RAccess::MenuCells;

int main() {
	// A 2 by 2 item in the corner and a 1 by 3 one against the right edge.
	const Grid bag{10, 4, {{0, 0, 2, 2}, {9, 0, 1, 3}}};
	const Hand charm{true, 1, 1}, spear{true, 1, 3};
	Check(NextFree(bag, charm, {0, 0}, false) == Cell{2, 0}, "the next free place in reading order");
	Check(NextFree(bag, charm, {2, 0}, true) == Cell{9, 3}, "back from the first one goes round to the last");
	Check(!NextFree({1, 1, {{0, 0, 1, 1}}}, charm, {0, 0}, false), "none in a full grid");
	Check(Under(bag, spear, {0, 0}) == std::vector<int>{0} && Under(bag, spear, {3, 0}).empty(), "what a held item lies over");
	Check(Under(bag, {true, 10, 1}, {0, 0}) == std::vector<int>({0, 1}), "both, each once");
	Check(FreeCells(bag) == 33, "free cells");
	Check(Room(bag) == std::vector<Shape>({{7, 4}, {9, 2}, {10, 1}}), "the shapes that have a place, largest first, none inside another");
	Check(Room({10, 4, {}}) == std::vector<Shape>({{10, 4}}), "an empty grid is one shape");
	Check(Room({1, 1, {{0, 0, 1, 1}}}).empty(), "a full one has none");
	Passed();
}
