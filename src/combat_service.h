#pragma once

#include "entity_radar.h"
#include "native_actions.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Fighting: which enemy a hand goes at, walking up to it, falling back from it, and the casts that need
// no fight. The character itself is MovementService's; a fight asks it for every step. UI thread only.
namespace D2RAccess::CombatService {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
void Reset();
// Forgets the enemy fought: another level, or a fault.
void Clear() noexcept;

// The hand's key went down: a fight, or one cast of a skill that is not an attack.
void BeginFight(const D2RL::PluginContext* context, const Lifecycle& state, NativeActions::Hand hand, uint64_t now);
void Fight(const D2RL::PluginContext* context, const Lifecycle& state, uint64_t now); // in its mode, when due
NativeActions::Hand FightingHand();
// One blow of the left hand's skill at `enemy`, which is on screen: walked up to first, or with
// `inPlace` struck at from where the character stands. Goes on by Fight, and ends by itself.
void Strike(const Lifecycle& state, const EntityRadar::Entity& enemy, bool inPlace, uint64_t now);
bool Striking();
// The key of the hand that fights came up.
void Release();

// The game's own quick cast (native_skill_hotkeys.h): the enemy it goes at, and a corpse skill's corpse.
bool AimQuickCast(int skill);
void QuickCastOnCorpse(int skill);
}
