#pragma once

#include "away_course.h"
#include "entity_model.h"
#include "collision_world.h"
#include "skill_facts.h"

#include <optional>
#include <vector>

// Where the cast of a skill key goes: into a fight with an enemy, at the target's place, the way an
// arrow or the key for away points, or where the player stands. Pure; docs/skill-hotkeys.md.
namespace D2RAccess::SkillAim {
using CollisionWorld::Position;

enum class Go {
	Fight,    // at the enemy the attack rules choose (CurrentTarget::Attack)
	Way,      // to a spot the way `way` points
	Target,   // to the current target's place, whatever it is
	Unit,     // on the current target itself: an enemy, an object, an item, another player
	Corpse,   // at the nearest usable corpse
	Here,     // where the player stands
	NoTarget, // it needs a target, or one of another kind
	NoFoes,   // it is to go away, and there is nothing to get away from
};
struct Aim {
	Go go = Go::Here;
	Position way;
	bool away = false;    // `way` leads from the enemies (Escape)
	bool inPlace = false; // no step is walked to reach a unit
};

// The directions held with the key. `arrow`: the world way of the arrows. `away`: the key for away was held, and
// `back`: the way back from the enemies, absent when there are none.
struct Pointed {
	std::optional<Position> arrow, back;
	bool away = false;
};
// `target`: what is chosen, if anything is. The arrow is the plainer wish, so it goes first. With away held nothing goes toward an enemy or the target.
Aim Choose(int skill, const Pointed& pointed, std::optional<EntityModel::Kind> target);

// GUESS: how far a leap or a whirl is asked to go, in subtiles. The game shortens it to the skill's
// own reach (INFERRED from the classic game).
inline constexpr double SpotReach = 16;
// The farthest spot toward `toward` the body can stand on, no farther off than that nor `reach`.
// `straight`: the way there has to be open too, for a skill that stays on the ground. None nearer
// than TeleportAim::MinHop counts.
std::optional<Position> Spot(const CollisionWorld::World& world, Position toward, double reach, bool straight);

// An enemy this near a landing makes it a bad one: the distance from which the key for away flees.
inline constexpr double FoeNear = BackAway::Watch::Near;
// Where a hop of `skill` away from the enemies lands. Of all the ground it can reach on the side the unit vector `way`
// points to, the spot nearest as far as it goes that way with no enemy within FoeNear; shorter hops and other headings
// are thus tried in the order of how little they give up. With an enemy near every one it is the spot farthest from
// them: the player still gets away from here. `foes`: every enemy known of, seen or not. `levelTeleport` as in
// TeleportAim::Toward. None when there is no ground on that side.
std::optional<Position> Escape(const CollisionWorld::World& world, int skill, Position way, const std::vector<Position>& foes, int levelTeleport);
}
