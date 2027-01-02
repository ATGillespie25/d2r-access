#include "object_reach.h"
#include "play_reach.h"
#include "test_support.h"

#include <initializer_list>
#include <string>

// From which cells the game takes the use of an object (docs/keyboard-actions.md#interaction-reach).
using namespace D2RAccess;
using ObjectReach::Size;
using ObjectReach::Spot;

namespace {
constexpr int X = 5304, Y = 6144;

// How far `at` lies outside first..last.
int Gap(int at, int first, int last) { return at < first ? first - at : at > last ? at - last : 0; }

// The rule as it was read in the game, in its own terms, against the cells.
void EverySize() {
	for (const Size size : {Size{1, 1}, Size{1, 2}, Size{2, 1}, Size{3, 2}, Size{4, 2}, Size{4, 1}, Size{1, 4}}) {
		const auto cells = ObjectReach::From(X, Y, size);
		const std::string what = " of " + std::to_string(size.width) + "x" + std::to_string(size.height);
		const int left = X - size.width / 2, top = Y - size.height / 2, right = left + size.width, bottom = top + size.height;
		for (int y = top - 5; y <= bottom + 5; ++y)
			for (int x = left - 5; x <= right + 5; ++x) {
				const int dx = Gap(x, left, right), dy = Gap(y, top, bottom);
				Check(cells.Has(x, y) == (dx <= 2 && dy <= 2 && (dx <= 1 || dy <= 1)), "the game's own test at every cell about one" + what);
			}
		for (int x = left; x <= right; ++x) Check(cells.Has(x, top - 2) && !cells.Has(x, top - 3) && cells.Has(x, bottom + 2) && !cells.Has(x, bottom + 3), "two cells above and below one" + what);
		for (int y = top; y <= bottom; ++y) Check(cells.Has(left - 2, y) && !cells.Has(left - 3, y) && cells.Has(right + 2, y) && !cells.Has(right + 3, y), "two cells left and right of one" + what);
		for (const int x : {left - 2, right + 2}) for (const int y : {top - 2, bottom + 2}) {
			const int in = x < left ? 1 : -1, down = y < top ? 1 : -1;
			Check(!cells.Has(x, y), "each corner cut off, for one" + what);
			Check(cells.Has(x + in, y) && cells.Has(x, y + down), "and the cells beside that corner not, for one" + what);
			Check(ObjectReach::At(cells, x + in, y) == Spot::Edge && ObjectReach::At(cells, x + in, y + down) == Spot::Edge,
				"with the corner next to them they are on the edge, for one" + what);
		}
		Check(ObjectReach::At(cells, left - 1, top) == Spot::Inside && ObjectReach::At(cells, right + 1, bottom) == Spot::Inside
			&& ObjectReach::At(cells, left - 2, top) == Spot::Edge && ObjectReach::At(cells, left - 3, top) == Spot::Out, "one cell in, every cell beside it will do as well" + what);
	}
}

// In plain numbers, for the two in the Blood Moor's hut.
void TheHut() {
	const auto chest = ObjectReach::From(5304, 6144, {1, 1}), bed = ObjectReach::From(5299, 6138, {4, 2});
	Check(chest.minX == 5302 && chest.maxX == 5307 && chest.minY == 6142 && chest.maxY == 6147, "a chest: two cells to the left and up, three to the right and down");
	Check(bed.minX == 5295 && bed.maxX == 5303 && bed.minY == 6135 && bed.maxY == 6141, "the bed's");
}

// As it was measured in the Jail, the Monastery and the Barracks: one cell from an open door's line the body is in its way.
void AnOpenDoor() {
	const auto across = ObjectReach::FromOpenDoor(17765, 6590, {3, 1});
	for (const int x : {17764, 17765, 17766}) {
		for (const int y : {6589, 6590, 6591}) Check(!across.Has(x, y), "an open door is not shut from its doorway or the cell beside it");
		for (const int y : {6588, 6592}) Check(across.Has(x, y) && ObjectReach::At(across, x, y) == Spot::Edge, "but from two cells off, at a stand");
	}
	Check(across.Has(17768, 6588) && across.Has(17768, 6592), "and from beside its end");
	const auto down = ObjectReach::FromOpenDoor(22770, 5160, {1, 4});
	for (const int x : {22769, 22770, 22771}) Check(!down.Has(x, 5160) && !down.Has(x, 5159), "the same for one that runs down");
	Check(down.Has(22768, 5160) && down.Has(22772, 5160), "two cells to either side of it");
	EntityModel::Entity door;
	door.position = {17765, 6590};
	door.size = Size{3, 1};
	Check(Play::AtThing(door, {17765, 6589}), "a shut door is opened from right beside it");
	door.openDoor = true;
	Check(!Play::AtThing(door, {17765, 6589}) && Play::AtThing(door, {17765, 6588}), "and an open one isn't shut from there");
}

void NoSize() {
	for (const Size size : {Size{0, 0}, Size{0, 3}, Size{3, 0}}) {
		const auto cells = ObjectReach::From(X, Y, size);
		for (int y = -3; y <= 3; ++y)
			for (int x = -3; x <= 3; ++x)
				Check(cells.Has(X + x, Y + y) == (std::abs(x) <= 1 && std::abs(y) <= 1), "an object with no size from the cells that touch its own");
		Check(ObjectReach::At(cells, X, Y) == Spot::Inside && ObjectReach::At(cells, X + 1, Y) == Spot::Edge, "and only its own is inside");
	}
}

void WhoGoesByIt() {
	EntityModel::Entity thing;
	thing.position = {5000, 5000};
	thing.footprint = {4, 2};
	Check(!Play::UsedFrom(thing) && Play::AtThing(thing, {5004.5, 5000}) && !Play::AtThing(thing, {5005, 5000}), "what is no loaded object goes by its distance");
	thing.size = Size{4, 2};
	Check(Play::AtThing(thing, {5004, 5000}) && !Play::AtThing(thing, {5005, 5000}) && Play::AtThing(thing, {5000, 5003}) && !Play::AtThing(thing, {5000, 5004}),
		"an object by its own cells");
}
}

int main() {
	EverySize();
	TheHut();
	AnOpenDoor();
	NoSize();
	WhoGoesByIt();
	Passed();
	return 0;
}
