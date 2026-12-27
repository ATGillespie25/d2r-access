#pragma once

#include "entity_radar.h"

// Whether a place the scanner lists for the first time on this map is news to the player
// (docs/speech-design.md, section 9, 29). Pure.
namespace D2RAccess::PlaceNews {
// `onArrival`: it was there as the player came into the area.
constexpr bool Worth(bool town, EntityRadar::Category category, bool questObject, bool onArrival) {
	if (questObject || !town) return true;
	// Every town has its stash and waypoint, and its ways out are the same in every game.
	return !onArrival && category != EntityRadar::Category::Stash && category != EntityRadar::Category::Waypoint;
}
}
