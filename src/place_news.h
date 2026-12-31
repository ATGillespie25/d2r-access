#pragma once

#include "entity_model.h"

#include <cmath>

// Whether a place the scanner lists for the first time on this map is news to the player
// (docs/speech-design.md, section 9, 29). Pure.
namespace D2RAccess::PlaceNews {
// Whether the player still stands where they came in, give or take a step.
inline bool Arriving(CollisionWorld::Position cameIn, CollisionWorld::Position now) {
	return std::hypot(now.x - cameIn.x, now.y - cameIn.y) <= 2;
}
// `onArrival`: it was there as the player came into the area.
constexpr bool Worth(bool town, EntityModel::Category category, bool questObject, bool onArrival) {
	if (questObject || !town) return true;
	// Every town has its stash and waypoint, and its ways out are the same in every game.
	return !onArrival && category != EntityModel::Category::Stash && category != EntityModel::Category::Waypoint;
}
}
