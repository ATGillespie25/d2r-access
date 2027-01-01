#pragma once

// From which cells the game takes the use of an object, a chest, a door or a portal: its own test 0x34BC90, which the host
// makes again. READ and MEASURED in 3.4.95041 (docs/keyboard-actions.md#interaction-reach). Pure, no game types.
namespace D2RAccess::ObjectReach {
struct Size { int width = 0, height = 0; }; // objects.txt SizeX and SizeY, whatever the object's collision

// Every cell counts from minX,minY to maxX,maxY, both included, but for the four in the corners when `cut`.
struct Cells {
	int minX = 0, minY = 0, maxX = 0, maxY = 0;
	bool cut = false;
	constexpr bool Has(int x, int y) const {
		return x >= minX && x <= maxX && y >= minY && y <= maxY && !(cut && (x == minX || x == maxX) && (y == minY || y == maxY));
	}
};

// The game's rectangle begins half the size before the object's cell, rounded down, and ends a whole size after that, so it
// reaches one cell farther right and down than the object is wide.
constexpr Cells From(int x, int y, Size size) {
	constexpr int Sized = 2, Point = 1; // how far off the rectangle still counts
	if (size.width < 1 || size.height < 1) return {x - Point, y - Point, x + Point, y + Point, false};
	const int left = x - size.width / 2, top = y - size.height / 2;
	return {left - Sized, top - Sized, left + size.width + Sized, top + size.height + Sized, true};
}

// Edge: the use is taken from here, but not from every cell beside it, and the host has a character on the run where it was a
// moment ago. Inside: from every cell beside it too.
enum class Spot { Out, Edge, Inside };
constexpr Spot At(const Cells& cells, int x, int y) {
	if (!cells.Has(x, y)) return Spot::Out;
	for (int dy = -1; dy <= 1; ++dy)
		for (int dx = -1; dx <= 1; ++dx)
			if (!cells.Has(x + dx, y + dy)) return Spot::Edge;
	return Spot::Inside;
}
}
