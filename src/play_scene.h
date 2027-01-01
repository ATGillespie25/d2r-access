#pragma once

#include "combat_target.h"
#include "current_target.h"
#include "entity_model.h"
#include "navigation_grid.h"
#include "play_lifecycle.h"
#include "play_reach.h"
#include "collision_world.h"

#include <cstdint>
#include <cstdio>
#include <optional>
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
	CollisionWorld::World world;
	Navigation::Grid grid; // the terrain layer: a monster in a doorway is not a wall
	std::vector<EntityModel::Entity> entities;
	bool read = false; // the entities could be read
	std::vector<uint32_t> dead; // the monsters that read found dying or dead
};
// What a walk looks for: `heading` is walked to, on the way to `goal` when that is something else, as past
// a teleport pad. `begins`: the walk is being set out on, not under way.
struct Errand {
	const EntityModel::Entity* heading = nullptr;
	const EntityModel::Entity* goal = nullptr;
	bool retreat = false, begins = false;
};
// `errand`: the world of a walk, with what walks were refused shut in it, which no fight reads: a barricade
// shut is one no blow reaches. Ground the player does not know is masked out of it too
// (known_ground_service.h), so nothing but the walk may go by that scene. Without one, the world as read.
bool Look(const Lifecycle& state, Scene& scene, bool exits, bool wholeLevel = false, const std::optional<Errand>& errand = std::nullopt);
// A fight's look with what walks were refused shut in it, but for the ground `enemy` stands on, to walk up to it by. Nothing
// when no such ground is about, or when there is no way to it so: then it is walked up to over the world as read.
std::optional<Scene> Round(const Scene& scene, const EntityModel::Entity& enemy);

// What `scene` shows of a thing followed; the ground's items are read only for one of them.
CurrentTarget::Reading ReadingOf(const Lifecycle& state, const Scene& scene, const EntityModel::Entity* thing, bool decisive);
// The target as it is now, for a key that acts on it: null when none is chosen.
const CurrentTarget::Tracked* TargetNow(const Lifecycle& state, const Scene& scene);
// Says that the target is lost, or not to be found, and is no place to go. A lost one is let go. `asked`: to answer a key.
bool SayAbsent(const CurrentTarget::Tracked& target, bool asked = true);
// How a thing followed was lost, or that it is out of reach: the answer to a key that `asked`, or the outcome of an order.
// An enemy's end told a moment ago is told again only to a key.
void SayLost(const CurrentTarget::Tracked& target, bool asked);
void SayRefused(const EntityModel::Entity& target);

// The monsters a key can mean, nearest first: those on screen, as a mouse could click them.
std::vector<CombatTarget::Candidate> Monsters(const Scene& scene);

// Walking steps to a thing, to any cell within `margin` of it; -1 when none is reached.
int Steps(const Navigation::Grid& grid, CollisionWorld::Position position, int margin);
// The steps to where the use key can use a thing from, as the walk to it has it (play_reach.h); -1 when it can't get there.
// `spent`: cells of an object that the game would not take the use from.
int UseSteps(const Navigation::Grid& grid, const EntityModel::Entity& entity, const std::vector<CollisionWorld::Position>& spent = {});

// An enemy a key takes by itself, as it is named: "Fallen, left". `name`: its name, or what is said in its place.
std::string Toward(const EntityModel::Entity& enemy, CollisionWorld::Position player, const std::string& name);
// What a thing is called wherever it is spoken of (TargetReadout::Name).
std::string NameOf(const EntityModel::Entity& entity);
// The same with an enemy's rank before it: where one is told that no key has named (TargetReadout::Ranked).
std::string RankedName(const EntityModel::Entity& entity);
// A thing by name, direction, distance and details, `detail` behind its own (TargetReadout::Full).
std::string Describe(const EntityModel::Entity& entity, CollisionWorld::Position offset, double distance, const std::string& detail = {}, bool asked = false);
// The same from where `world` has the player; `steps` on foot, -1 when no way is known.
std::string Describe(const CollisionWorld::World& world, const EntityModel::Entity& entity, int steps);
}
