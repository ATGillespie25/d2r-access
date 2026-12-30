#pragma once

#include "grid_jump.h"

#include <optional>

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
// One cell on, round to the other end of the row or column with `wrap`; the same cell when it stays.
Cell Step(const Grid& grid, const Hand& hand, Cell from, GridJump::Direction direction, bool wrap);
}
