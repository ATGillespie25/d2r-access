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
};
struct Aim { Go go = Go::Here; Position way; };

// `arrow`: the world way the held arrows point, `away`: the way back from the enemies while that key is
// held; absent when not held. The arrow is the plainer wish, so it goes first.
Aim Choose(int skill, const std::optional<Position>& arrow, const std::optional<Position>& away, bool target);

// How far a leap or a whirl is asked to go, in subtiles. Policy: the game shortens it to the skill's
// own reach (INFERRED from the classic game).
inline constexpr double SpotReach = 16;
// The farthest spot toward `toward` the body can stand on, no farther off than that nor `reach`.
// `straight`: the way there has to be open too, for a skill that stays on the ground. None nearer
// than TeleportAim::MinHop counts.
std::optional<Position> Spot(const Radar::World& world, Position toward, double reach, bool straight);
}
