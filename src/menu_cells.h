#pragma once

#include "grid_jump.h"

#include <optional>
#include <vector>

// A held item over a grid: where the item would lie, which the arrows move cell by cell. It never sticks out of the
// grid. Pure. docs/menus.md
namespace D2RAccess::MenuCells {
using GridJump::Cell;
using GridJump::Grid;

// In cells. An item whose size is not known goes as one cell.
struct Hand {
	bool full = false;
	int width = 1, height = 1;
};

// The cell nearest to `cell` that the item can begin on.
Cell Fit(const Grid& grid, const Hand& hand, Cell cell);
bool Free(const Grid& grid, const Hand& hand, Cell cell);
// In reading order.
std::optional<Cell> FirstFree(const Grid& grid, const Hand& hand);
// The next cell in reading order that is free, round at the ends; the one before with `back`. Nothing when none
// other than `from` is, and `from` itself when only it is.
std::optional<Cell> NextFree(const Grid& grid, const Hand& hand, Cell from, bool back);
// The items the held one would lie over there, as indexes into the grid's, in reading order.
std::vector<int> Under(const Grid& grid, const Hand& hand, Cell cell);
// An item's shape that has a free place.
struct Shape {
	int width = 0, height = 0;
	bool operator==(const Shape&) const = default;
};
// The largest of them, only those no other contains, the largest area first.
std::vector<Shape> Room(const Grid& grid);
int FreeCells(const Grid& grid);
// One cell on, round to the other end of the row or column with `wrap`; the same cell when it stays.
Cell Step(const Grid& grid, const Hand& hand, Cell from, GridJump::Direction direction, bool wrap);
}
