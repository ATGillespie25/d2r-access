#pragma once

#include "entity_model.h"

#include <algorithm>
#include <cmath>
#include <optional>

// How near the character has to be to a thing to use it, for the walks and for the level's map alike. An object is used from the
// cells the game itself allows (UsedFrom), anything else from within a distance of our own.
namespace D2RAccess::Play {
// What is no object, or an object not loaded, is used from this near, plus half its footprint. GUESS, between the game's own: 4
// for an item, 2 or 5 for a townsperson (READ, 0x101910; docs/keyboard-actions.md). No use of these was seen refused for it.
inline constexpr double UseReach = 3;
inline double Distance(CollisionWorld::Position a, CollisionWorld::Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
inline double HalfFootprint(const EntityModel::Entity& entity) {
	const auto side = std::max(entity.footprint.width, entity.footprint.height);
	return side > 1 ? (side - 1) / 2.0 : 0;
}
// The cells a loaded object is used from; nothing for any other thing.
inline std::optional<ObjectReach::Cells> UsedFrom(const EntityModel::Entity& entity) {
	if (!entity.size) return std::nullopt;
	const int x = static_cast<int>(std::lround(entity.position.x)), y = static_cast<int>(std::lround(entity.position.y));
	return entity.openDoor ? ObjectReach::FromOpenDoor(x, y, *entity.size) : ObjectReach::From(x, y, *entity.size);
}
inline ObjectReach::Spot SpotOf(const ObjectReach::Cells& cells, CollisionWorld::Position at) {
	return ObjectReach::At(cells, static_cast<int>(std::lround(at.x)), static_cast<int>(std::lround(at.y)));
}
// Whether a walk counts as there.
inline bool AtThing(const EntityModel::Entity& entity, CollisionWorld::Position player) {
	const auto cells = UsedFrom(entity);
	return cells ? SpotOf(*cells, player) != ObjectReach::Spot::Out : Distance(player, entity.position) <= UseReach + HalfFootprint(entity);
}
// How near a cell must be to count as beside a thing. A shut door's collision
// is its own DOOR bit, not a footprint, and covers the cell beside its anchor:
// 2026-09-29 D said "Nothing to use here" two cells from one, and comma and
// full stop never listed one. It counts within its own length.
inline int Margin(const EntityModel::Entity& entity) {
	const double door = entity.doorSpan > 1 ? (entity.doorSpan - 1) / 2.0 : 0;
	return 1 + static_cast<int>(std::ceil(std::max(HalfFootprint(entity), door)));
}
}
