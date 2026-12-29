#pragma once

#include "collision_world.h"

#include <algorithm>
#include <cmath>

// The game's melee rule: 0x348650 (D2MOO UNITS_IsInMeleeRange) without its own
// collision test, for which a line of sight over the terrain stands in. Distances are
// half-subtiles. Pure. docs/controller-targeting.md#melee-reach
namespace D2RAccess::AttackReach {
inline constexpr int PlayerSize = 2;  // every player's SizeX
inline constexpr int MonsterSize = 2; // MonStats2 SizeX is not read: the Fallen, their shamans and zombies are 2

// D2R 3.3.93787, READ in 0x325200 and byte-identical to D2MOO's table: the
// distance by [dy][dx] between two units standing close, before the size corrections.
inline constexpr int Near = 8;
inline constexpr int NearDistance[Near][Near] = {
	{-1, -1, -1, 0, 2, 4, 6, 8}, {-1, -1, 0, 1, 2, 4, 6, 8}, {-1, 0, 0, 2, 3, 5, 7, 8}, {0, 1, 2, 2, 4, 5, 7, 8},
	{2, 2, 3, 4, 5, 6, 7, 9}, {4, 4, 5, 5, 6, 7, 8, 9}, {6, 6, 7, 7, 7, 8, 10, 10}, {8, 8, 8, 8, 9, 9, 10, 11},
};
inline constexpr int LargeSize = 4, MediumSize = 3, SmallSize = 1;

// 0x325200 (D2Common_10399): how far apart two units' footprints are, `dx` and `dy` in whole subtiles.
constexpr int UnitDistance(int dx, int dy, int sizeA, int sizeB) {
	dx = dx < 0 ? -dx : dx;
	dy = dy < 0 ? -dy : dy;
	if (dx < Near && dy < Near && sizeA < LargeSize && sizeB < LargeSize) {
		int distance = NearDistance[dy][dx];
		if (distance < 0) return 0;
		if (sizeA == MediumSize || sizeB == MediumSize) distance = std::max(distance - 1, 0);
		if (sizeA <= SmallSize || sizeB <= SmallSize) ++distance;
		return distance;
	}
	const int reach = sizeA / 2 + sizeB / 2;
	const int x = std::max(dx - reach, 0), y = std::max(dy - reach, 0);
	return 2 * std::max(x, y) + std::min(x, y);
}

// The same between the player at `from` and a monster at `at`.
inline int MonsterDistance(CollisionWorld::Position from, CollisionWorld::Position at) {
	const auto cell = [](double value) { return static_cast<int>(std::floor(value)); };
	return UnitDistance(cell(at.x) - cell(from.x), cell(at.y) - cell(from.y), PlayerSize, MonsterSize);
}

constexpr bool InMeleeRange(int distance, int meleeRange, int bonus = 0) {
	return distance <= 0 || distance <= meleeRange + 1 + bonus;
}
}
