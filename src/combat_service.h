#pragma once

#include "entity_model.h"
#include "native_actions.h"
#include "native_skill_hotkeys.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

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
	bool follows = false; // the skill has just been named: the enemy's name follows on from that
};
// The key of the skill `hand` holds went down: a fight with the enemy meant, by the rules of
// CurrentTarget::Attack. It strikes until Release; a key come up before the first strike still gets one.
void BeginFight(const Lifecycle& state, NativeActions::Hand hand, const Manner& manner, uint64_t now);
// In its mode, when due. `free`: no earlier cast is under way (CastGate), else an order given now would be lost.
void Fight(const D2RL::PluginContext* context, const Lifecycle& state, bool free, uint64_t now);
// The last look had an order to give and the character was not free for it: the next look is wanted once that is so.
bool Waits();
// The key came up. May be told so again.
void Release(uint64_t now);

// One blow of the left hand's own skill at `enemy`: walked up to first, however far when it is not `inView`, or with
// `inPlace` struck at from where the character stands. A skill that is no attack is cast once, at that target or not at all.
// Goes on by Fight, and ends by itself.
// `named`: the key has said which enemy, so the walk up to it does not say its name again.
void Strike(const Lifecycle& state, const EntityModel::Entity& enemy, bool inPlace, bool inView, uint64_t now, bool named = false);
// One blow is on its way, walking up included: an arrow pressed ends it. One struck in place walks nowhere.
bool WalkingUp();
// The fight or the blow under way is still walking up to its enemy, and whether that is the enemy chosen now, if one is.
bool WalksUp();
bool AtChosen();
// The hold's last look found nothing it could do: no enemy, none in reach, or no world to read.
bool Stuck();
// One blow is on its way; the second, whether its enemy was not in view yet; the third, whether it was, and the blow is Strike's.
bool Striking();
bool WalkingFar();
bool StrikingOwn();
// How many blows and casts the game was given from here.
uint64_t Strikes();

// The game's own quick cast (native_skill_hotkeys.h): the enemy it goes at, and a corpse skill's corpse.
NativeSkillHotkeys::QuickAim AimQuickCast(int skill);
void QuickCastOnCorpse(int skill);
}
