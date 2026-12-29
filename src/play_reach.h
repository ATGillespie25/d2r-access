#pragma once

#include "entity_radar.h"

#include <algorithm>
#include <cmath>

// How near the character has to be to a thing to use it, for the walks and for the level's map alike.
namespace D2RAccess::Play {
// A thing is used from this near, plus half its footprint. GUESS, between the game's own: 4 for an item, 2 or 5 for a
// townsperson (READ, 0x101910; docs/keyboard-actions.md).
inline constexpr double UseReach = 3;
inline double Distance(CollisionWorld::Position a, CollisionWorld::Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
inline double HalfFootprint(const EntityRadar::Entity& entity) {
	const auto side = std::max(entity.footprint.width, entity.footprint.height);
	return side > 1 ? (side - 1) / 2.0 : 0;
}
// How near a cell must be to count as reaching a thing. A shut door's collision
// is its own DOOR bit, not a footprint, and covers the cell beside its anchor:
// 2026-09-29 D said "Nothing to use here" two cells from one, and comma and
// full stop never listed one. It is reached from within its own length.
inline int Margin(const EntityRadar::Entity& entity) {
	const double door = entity.doorSpan > 1 ? (entity.doorSpan - 1) / 2.0 : 0;
	return 1 + static_cast<int>(std::ceil(std::max(HalfFootprint(entity), door)));
}
}
