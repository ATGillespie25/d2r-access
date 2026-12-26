#pragma once

#include "combat_target.h"
#include "current_target.h"
#include "entity_radar.h"
#include "navigation_grid.h"
#include "play_lifecycle.h"
#include "play_reach.h"
#include "radar.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// One look at the world round the player, for a decision about to be made, and what is asked of it.
// Holds nothing between looks. UI thread only.
namespace D2RAccess::Play {
std::string Format(const char* format, auto... args) {
	char buffer[512]{};
	std::snprintf(buffer, sizeof(buffer), format, args...);
	return buffer;
}

// What is around the player right now. Read fresh for every decision: the
// monsters move, and so has the player.
struct Scene {
	Radar::World world;
	Navigation::Grid grid; // the terrain layer: a monster in a doorway is not a wall
	std::vector<EntityRadar::Entity> entities;
	bool read = false; // the entities could be read
	std::vector<uint32_t> dead; // the monsters that read found dying or dead
};
// `walking`: the world of a walk, with what walks were refused shut in it, which no fight reads:
// a barricade shut is one no blow reaches.
bool Look(const Lifecycle& state, Scene& scene, bool exits, bool wholeLevel = false, bool walking = false);

// What `scene` shows of a thing followed; the ground's items are read only for one of them.
CurrentTarget::Reading ReadingOf(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity* thing, bool decisive);
// The target as it is now, for a key that acts on it: null when none is chosen.
const CurrentTarget::Tracked* TargetNow(const Lifecycle& state, const Scene& scene);
// Says that the target is lost, or not to be found, and is no place to go. A lost one is let go.
bool SayAbsent(const CurrentTarget::Tracked& target);

// The monsters a key can mean, nearest first: those on screen, as a mouse could click them.
std::vector<CombatTarget::Candidate> Monsters(const Scene& scene);

// Walking steps to a thing, to any cell within `margin` of it; -1 when none is reached.
int Steps(const Navigation::Grid& grid, Radar::Position position, int margin);
// The steps to where the use key can use a thing from.
int UseSteps(const Navigation::Grid& grid, const EntityRadar::Entity& entity);

// What a thing is called wherever it is spoken of (TargetReadout::Name).
std::string NameOf(const EntityRadar::Entity& entity);
// A thing by name, direction and distance (target_readout.h), `detail` right after its name.
std::string Describe(const EntityRadar::Entity& entity, Radar::Position offset, double distance, const std::string& detail = {});
// The same from where `world` has the player; `steps` on foot, -1 when no way is known.
std::string Describe(const Radar::World& world, const EntityRadar::Entity& entity, int steps);
}
