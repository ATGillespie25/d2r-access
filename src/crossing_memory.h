#pragma once

#include "collision_world.h"

#include <cstdint>
#include <optional>
#include <vector>

// Where the game has shown an area border to be walkable, kept for the game.
// A border is named by the middle of the edge two areas share, which is often
// in the trees or cliffs lining it; the crossing itself is known only while
// its rooms are loaded (ZoneTransitions::Find). 2026-10-14, Cold Plains: a
// tester crossed into the Stony Field, came back by waypoint, and
// guidance refused the Stony Field eight times from 129 to 334 units away, because the
// way was planned to the middle of the edge. docs/level-exits.md#area-borders
namespace D2RAccess::CrossingMemory {
// The crossings ZoneTransitions::Find gave on `level` of game `session`.
void Note(uint64_t session, int level, const std::vector<CollisionWorld::LevelExit>& crossings);
// The crossing into `destination` seen nearest `near`, in this game; with `toward`, the one nearest
// that point (a pass-through's gate).
std::optional<CollisionWorld::Position> Find(uint64_t session, int level, uint32_t destination, CollisionWorld::Position near,
	std::optional<CollisionWorld::Position> toward = std::nullopt);
// All of them, in that order.
std::vector<CollisionWorld::Position> All(uint64_t session, int level, uint32_t destination, CollisionWorld::Position near,
	std::optional<CollisionWorld::Position> toward = std::nullopt);
void Clear();
}
