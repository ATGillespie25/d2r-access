#include "menu_cells.h"

#include "menu_order.h"

#include <algorithm>

namespace D2RAccess::MenuCells {
namespace {
// How many cells along each side the item can begin on.
int Across(const Grid& grid, const Hand& hand) { return std::max(1, grid.width - std::max(1, hand.width) + 1); }
int Down(const Grid& grid, const Hand& hand) { return std::max(1, grid.height - std::max(1, hand.height) + 1); }
}

Cell Fit(const Grid& grid, const Hand& hand, Cell cell) {
	return {std::clamp(cell.x, 0, Across(grid, hand) - 1), std::clamp(cell.y, 0, Down(grid, hand) - 1)};
}

bool Free(const Grid& grid, const Hand& hand, Cell cell) {
	if (Fit(grid, hand, cell) != cell || hand.width > grid.width || hand.height > grid.height) return false;
	for (int y = 0; y < std::max(1, hand.height); ++y)
		for (int x = 0; x < std::max(1, hand.width); ++x)
			if (GridJump::ItemAt(grid, {cell.x + x, cell.y + y}) != GridJump::Empty) return false;
	return true;
}

std::optional<Cell> FirstFree(const Grid& grid, const Hand& hand) {
	for (int y = 0; y < Down(grid, hand); ++y)
		for (int x = 0; x < Across(grid, hand); ++x)
			if (Free(grid, hand, {x, y})) return Cell{x, y};
	return std::nullopt;
}

std::optional<Cell> NextFree(const Grid& grid, const Hand& hand, Cell from, bool back) {
	const int across = Across(grid, hand), count = across * Down(grid, hand);
	const Cell at = Fit(grid, hand, from);
	const int start = at.y * across + at.x;
	for (int step = 1; step <= count; ++step) {
		const int i = (start + (back ? count - step : step)) % count;
		if (Free(grid, hand, {i % across, i / across})) return Cell{i % across, i / across};
	}
	return std::nullopt;
}

std::vector<int> Under(const Grid& grid, const Hand& hand, Cell cell) {
	std::vector<int> items;
	for (int y = 0; y < std::max(1, hand.height); ++y)
		for (int x = 0; x < std::max(1, hand.width); ++x)
			if (const int item = GridJump::ItemAt(grid, {cell.x + x, cell.y + y});
				item != GridJump::Empty && std::ranges::find(items, item) == items.end()) items.push_back(item);
	return items;
}

std::vector<Shape> Room(const Grid& grid) {
	std::vector<Shape> shapes;
	// From the widest: a shape is kept when it is taller than every wider one.
	int tallest = 0;
	for (int width = grid.width; width > 0; --width) {
		int height = tallest;
		while (height < grid.height && FirstFree(grid, {true, width, height + 1})) ++height;
		if (height > tallest) shapes.push_back({width, tallest = height});
	}
	std::ranges::stable_sort(shapes, [](const Shape& a, const Shape& b) { return a.width * a.height > b.width * b.height; });
	return shapes;
}

int FreeCells(const Grid& grid) {
	int count = 0;
	for (int y = 0; y < grid.height; ++y)
		for (int x = 0; x < grid.width; ++x) count += GridJump::ItemAt(grid, {x, y}) == GridJump::Empty ? 1 : 0;
	return count;
}

Cell Step(const Grid& grid, const Hand& hand, Cell from, GridJump::Direction direction, bool wrap) {
	using GridJump::Direction;
	Cell cell = Fit(grid, hand, from);
	const auto along = [&](int& at, int count, int delta) {
		at = static_cast<int>(MenuOrder::Next(static_cast<size_t>(at), static_cast<size_t>(count), delta, wrap).at);
	};
	switch (direction) {
	case Direction::Left:  along(cell.x, Across(grid, hand), -1); break;
	case Direction::Right: along(cell.x, Across(grid, hand), 1); break;
	case Direction::Up:    along(cell.y, Down(grid, hand), -1); break;
	case Direction::Down:  along(cell.y, Down(grid, hand), 1); break;
	}
	return cell;
}
}
