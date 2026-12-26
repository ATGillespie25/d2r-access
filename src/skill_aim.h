#pragma once

#include "radar.h"
#include "skill_facts.h"

#include <optional>

// Where the cast of a skill key goes: into a fight with an enemy, at the target's place, the way an
// arrow or the key for away points, or where the player stands. Pure; docs/skill-hotkeys.md.
namespace D2RAccess::SkillAim {
using Radar::Position;

enum class Go {
	Fight,    // at the enemy the attack rules choose (CurrentTarget::Attack)
	Way,      // to a spot the way `way` points
	Target,   // to the current target's place, whatever it is
	Corpse,   // at the nearest usable corpse
	Here,     // where the player stands
	NoTarget, // it needs a place to go, and none is pointed at
	NoFoes,   // it is to go away, and there is nothing to get away from
};
struct Aim { Go go = Go::Here; Position way; };

// The directions held with the key. `arrow`: the world way of the arrows. `away`: the key for away was held, and
// `back`: the way back from the enemies, absent when there are none.
struct Pointed {
	std::optional<Position> arrow, back;
	bool away = false;
};
// The arrow is the plainer wish, so it goes first. With away held nothing goes toward an enemy or the target.
Aim Choose(int skill, const Pointed& pointed, bool target);

// How far a leap or a whirl is asked to go, in subtiles. Policy: the game shortens it to the skill's
// own reach (INFERRED from the classic game).
inline constexpr double SpotReach = 16;
// The farthest spot toward `toward` the body can stand on, no farther off than that nor `reach`.
// `straight`: the way there has to be open too, for a skill that stays on the ground. None nearer
// than TeleportAim::MinHop counts.
std::optional<Position> Spot(const Radar::World& world, Position toward, double reach, bool straight);
}
