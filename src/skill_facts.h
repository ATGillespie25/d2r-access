#pragma once

#include "generated/skill_attacks.h"
#include "generated/skill_tree.h"
#include "teleport_aim.h"

#include <algorithm>

// What a skill key has to know of a skill beyond generated/skill_attacks.h: which are auras, which go
// to a spot on the ground, which move the player. Pure. Where a list is ours, its source is given.
namespace D2RAccess::SkillFacts {
// The Paladin's two pages of auras (generated/skill_tree.h: class 3, Offensive and Defensive Auras).
inline constexpr int Paladin = 3, OffensiveAuras = 2, DefensiveAuras = 3;
constexpr bool IsAura(int skill) {
	for (const auto& node : Generated::SkillTree)
		if (node.skill == skill) return node.playerClass == Paladin && (node.page == OffensiveAuras || node.page == DefensiveAuras);
	return false;
}

// Town Portal goes by three ids: the scroll's, the tome's, and the one a slot holds, which the
// slot's getter gives as one of the other two (READ, docs/skill-bar.md).
inline constexpr int PortalScroll = 219, PortalTome = 220, PortalSlot = 359;
constexpr bool IsPortal(int skill) { return skill == PortalScroll || skill == PortalTome || skill == PortalSlot; }
constexpr bool Same(int a, int b) { return a == b || (IsPortal(a) && IsPortal(b)); }

// Skills that act on a spot of ground, not on a unit, by skills.txt id. INFERRED from how the classic
// game plays; the generated tables do not tell them apart. Given the enemy's place, one is cast there.
inline constexpr int GroundSkills[] = {
	51, 56, 59, 62,                         // Fire Wall, Meteor, Blizzard, Hydra
	66, 71, 72, 76, 77, 78, 81, 82, 86, 87, // the Necromancer's curses, and Bone Wall
	88, 91,                                 // Bone Prison, Lower Resist
	234, 244,                               // Fissure, Volcano
	256, 261, 262, 271, 272, 273, 276,      // Shock Field, the sentries, Mind Blast
	393, 396, 400,                          // the Warlock's sigils, by their names alone
};
constexpr bool OnGround(int skill) { return std::ranges::binary_search(GroundSkills, skill); }

// Skills that take the player to a spot. The blows among them go at an enemy unless a direction is
// held. INFERRED like the list above. Charge and Dragon Flight need an enemy, and Blade Warp is not
// known well enough: those are cast as any attack.
inline constexpr int Leap = 132, LeapAttack = 143, Whirlwind = 151;
constexpr bool MovesPlayer(int skill) { return skill == TeleportAim::Skill || skill == Leap; }
constexpr bool StrikesOnTheMove(int skill) { return skill == LeapAttack || skill == Whirlwind; }
// Whether a direction held with the key is where it goes.
constexpr bool GoesAWay(int skill) { return MovesPlayer(skill) || StrikesOnTheMove(skill); }

// Whether a cast is meant for an enemy, and is worth a fight's walking up and its repeats.
constexpr bool Fights(int skill) {
	return !MovesPlayer(skill) && !Generated::SkillTargetsCorpse(skill)
		&& (Generated::SkillAttackFor(skill) != Generated::SkillAttack::None || Generated::SkillRequiresEnemy(skill) || OnGround(skill));
}
}
