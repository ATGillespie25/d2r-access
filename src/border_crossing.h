#pragma once

#include "entity_radar.h"
#include "level_route.h"
#include "native_level_areas.h"
#include "play_lifecycle.h"
#include "radar.h"

#include <cstdint>
#include <optional>
#include <vector>

// Where the border between two areas is walked across: where both levels' floor meets, rarely at the middle
// of the shared edge that names it. UI thread only. docs/beacon.md#area-borders
namespace D2RAccess::BorderCrossing {
// Moves `entity`, a border, to its crossing, loaded or seen this game: of several openings the nearest that
// `world` does not show cut off, if there is one. Gives the stretch of shared edge to reach while no crossing
// is known, else nothing.
std::optional<LevelRoute::Area> Place(uint32_t player, uint64_t session, int level, const Radar::World& world,
	EntityRadar::Entity& entity);

// ---- for the beacon ----

struct Border {
	enum class Kind { None, Crossing, Unknown } kind = Kind::None;
	LevelRoute::Area edge; // of an unknown crossing: this area's last cells along the shared edge
	std::optional<Radar::Position> gate; // of the pass-through it leads into
};
// The same without the choice between openings.
Border Locate(const Play::Lifecycle& state, const Radar::World& world, EntityRadar::Entity& entity);
// Where a way to an unknown crossing may end.
LevelRoute::Area Along(const Border& border, const EntityRadar::Entity& entity);
// When `entity` leads into a level only passed through, the gates such ways lead to, `areas` read for them
// (docs/level-exits.md#pass-through-levels); nothing for any other exit.
std::vector<Radar::LevelExit> Gates(const Play::Lifecycle& state, const EntityRadar::Entity& entity, Radar::Position player,
	std::vector<NativeLevelAreas::Area>& areas);
std::optional<Radar::Position> GateBeyond(const EntityRadar::Entity& entity, const std::vector<Radar::LevelExit>& gates);
// Whether `to` is an area the player walks into from `from` across their shared edge.
bool Across(int from, int to);
}
