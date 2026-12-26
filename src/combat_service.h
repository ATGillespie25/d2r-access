#pragma once

#include "entity_radar.h"
#include "native_actions.h"
#include "native_skill_hotkeys.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

namespace D2RAccess::SteerHold { enum class Body : uint8_t; }

// Fighting: which enemy a hand goes at, walking up to it, falling back from it, striking. The character
// itself is MovementService's; a fight asks it for every step. UI thread only.
namespace D2RAccess::CombatService {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
void Reset();
// Forgets the enemy fought: another level, or a fault.
void Clear() noexcept;

// How a fight goes about it. Where a skill key and Shift were pressed, or S is held.
struct Manner {
	bool inPlace = false; // strikes from where the character stands, however far the enemy
	bool atFeet = false;  // with no enemy about, the skill is cast once where the character stands
};
// The key of the skill `hand` holds went down: a fight with the enemy meant, by the rules of
// CurrentTarget::Attack. It strikes until Release; a key come up before the first strike still gets one.
void BeginFight(const Lifecycle& state, NativeActions::Hand hand, const Manner& manner, uint64_t now);
void Fight(const D2RL::PluginContext* context, const Lifecycle& state, uint64_t now); // in its mode, when due
void Attend(SteerHold::Body body, uint64_t now); // what the character is about, at every update (MovementService::Attend)
// The key came up. May be told so again.
void Release(const Lifecycle& state, uint64_t now);

// One blow of the left hand's own skill at `enemy`: walked up to first, or with `inPlace` struck at from
// where the character stands. A skill that is no attack is cast once, at that target or not at all.
// `named`: the player has just heard its name. Goes on by Fight, and ends by itself.
void Strike(const EntityRadar::Entity& enemy, bool inPlace, bool named, uint64_t now);
// One blow is on its way, walking up included: an arrow pressed ends it. One struck in place walks nowhere.
bool WalkingUp();
// One blow is on its way; the other, whether it is Strike's.
bool Striking();
bool StrikingOwn();
// When the game was last given a strike, as GetTickCount64 counts; 0 for never.
uint64_t LastStrike();

// The game's own quick cast (native_skill_hotkeys.h): the enemy it goes at, and a corpse skill's corpse.
NativeSkillHotkeys::QuickAim AimQuickCast(int skill);
void QuickCastOnCorpse(int skill);
}
