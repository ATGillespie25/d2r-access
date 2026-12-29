#include "passage_squeeze.h"
#include "test_support.h"

#include <cstdlib>
#include <vector>

using namespace D2RAccess;
using namespace PassageSqueeze;
namespace {
constexpr int Size = 40;
// Native PLAYER_PATH walking mask and the collision bits it selects.
constexpr uint16_t PlayerPath = 0x1C09, Wall = 1, Monster = 0x100, NoPath = 0x1000;

void Touching() {
	CollisionWorld::World world;
	world.player = {10, 10};
	world.subtileFraction = {0.5, 0.5};
	world.walkingMask = PlayerPath;
	world.bodyPattern = 1; // the player's cross (docs/collision-semantics.md)
	world.rooms.push_back({0, 0, Size, Size, std::vector<uint16_t>(Size * Size)});
	const auto put = [&](int x, int y, uint16_t flags) { world.rooms[0].cells[static_cast<size_t>(y) * Size + x] = flags; };
	Check(!Contact(world, {1, 0}), "open ground is no contact");
	put(12, 10, Wall);
	Check(Contact(world, {1, 0}), "a wall two cells along the push is contact");
	Check(!Contact(world, {-1, 0}) && !Contact(world, {}), "the other way, or no push, is not");
	put(12, 10, 0);
	put(13, 10, Wall);
	Check(!Contact(world, {1, 0}), "a wall three cells away is not yet touching");
	put(11, 10, Monster | NoPath);
	Check(!Contact(world, {1, 0}), "a creature in the way is not terrain");
	put(11, 11, Wall);
	Check(Contact(world, {1, 1}), "a diagonal push meets the wall on its diagonal");
	put(11, 11, 0);
	for (int x = 0; x < Size; ++x) put(x, 12, Wall);
	Check(Contact(world, {1, 1}), "a diagonal push (screen down) meets a wall two cells away on one axis");
	Check(Contact(world, {-1, 1}), "and so does the other diagonal (screen left)");
	for (int x = 0; x < Size; ++x) put(x, 12, 0);
	for (int x = 0; x < Size; ++x) put(x, 13, Wall);
	Check(!Contact(world, {1, 1}), "a wall three cells away on that axis is not yet touching");
	for (int x = 0; x < Size; ++x) put(x, 13, 0);
	put(11, 9, Wall);
	Check(Contact(world, {1, 0}), "a ragged border beside the push line still touches the body");
	put(11, 9, 0);
	world.player = {Size - 2, 10};
	Check(Contact(world, {1, 0}), "the edge of the map, where no room is, is a wall as the game reads it (a tester)");
	Check(!Contact(world, {-1, 0}), "and open ground the other way is not");
	world.player = {10, 10};
}

// The Arcane Sanctuary's stairs run along a world diagonal, three cells wide in each row (a
// tester, 2026-10-23: stuck on them with wall sliding refused).
void Squeezed() {
	CollisionWorld::World world;
	world.player = {20, 20};
	world.subtileFraction = {0.5, 0.5};
	world.walkingMask = PlayerPath;
	world.bodyPattern = 1;
	world.rooms.push_back({0, 0, Size, Size, std::vector<uint16_t>(Size * Size)});
	auto& cells = world.rooms[0].cells;
	Check(Squeezes(world) == 0, "open ground threads no passage");
	for (int y = 0; y < Size; ++y)
		for (int x = 0; x < Size; ++x) cells[static_cast<size_t>(y) * Size + x] = std::abs(x - y) <= 1 ? 0 : Wall;
	const uint8_t stairs = Squeezes(world);
	Check((stairs >> Way({1, 1}) & 1) && (stairs >> Way({-1, -1}) & 1), "up and down a diagonal stairway is a passage");
	Check(!(stairs >> Way({-1, 1}) & 1) && !(stairs >> Way({1, -1}) & 1), "across it, into its wall, is not");
	for (int y = 0; y < Size; ++y)
		for (int x = 0; x < Size; ++x) cells[static_cast<size_t>(y) * Size + x] = y >= 18 && y <= 23 ? 0 : Wall;
	Check(!(Squeezes(world) >> Way({1, 0}) & 1), "a corridor six cells wide is open enough to stop in");
}
}

int main() {
	Check(Way({0.6, 0.8}) == 1 && Way({-1, 0}) == 4 && Way({0.1, -1}) == 6, "a push heads one of eight ways, 45 degrees apart");
	Touching();
	Squeezed();
	Passed();
}
