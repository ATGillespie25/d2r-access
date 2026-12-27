#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"
#include "radar.h"

#include <cstdint>

// The act key: what it does with the current target, by what that is (CurrentTarget::ForUse). It holds
// nothing: the walk to it is MovementService's, the blow CombatService's, and both ClickService's while its trial is on.
// UI thread only.
namespace D2RAccess::ActService {
// `inPlace`: an enemy is struck from where the character stands; for anything else it changes nothing.
void Begin(const Play::Lifecycle& state, bool inPlace, uint64_t now);
// One blow at an enemy on the screen, `player` being where the character stands. `named` as in CombatService::Strike.
void Strike(const Play::Lifecycle& state, Radar::Position player, const EntityRadar::Entity enemy, bool inPlace, bool named, uint64_t now);
// Every update, before anything else gives the character an order: goes on with what a click left undone.
void Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);
}
