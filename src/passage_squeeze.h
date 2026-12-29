#pragma once

#include "collision_world.h"

#include <cmath>
#include <cstdint>
#include <numbers>

// Where terrain hems the player in: on stairs and in gaps a few cells wide the game's own slide is left to
// the stick, which would otherwise stick there. docs/wall-sliding.md
namespace D2RAccess::PassageSqueeze {
// The farthest edge of the widest native footprint (3x3) is one cell from its
// centre, so the wall it presses against is at most two cells away on either
// axis: two cells along a straight push, its corner's diagonal along a slanted one.
inline constexpr int ContactCells = 2;
// A quarter cell: the walk along the push enters every cell it crosses but a corner clip.
inline constexpr double ContactStep = 0.25;
// Whether terrain (never a creature) blocks the push within ContactCells, on
// either axis, of the player's exact position.
bool Contact(const CollisionWorld::World& world, CollisionWorld::Position push);
// The eight world ways a push can head, 0 along +x and each next one 45 degrees on toward +y.
inline int Way(CollisionWorld::Position push) {
	const long turns = std::lround(std::atan2(push.y, push.x) / (std::numbers::pi / 4));
	return static_cast<int>((turns % 8 + 8) % 8);
}
// Bit `Way` for each way the player threads a passage along: terrain in Contact on both sides
// across it, as on a stairway or in a gap a few cells wide.
uint8_t Squeezes(const CollisionWorld::World& world);
}
