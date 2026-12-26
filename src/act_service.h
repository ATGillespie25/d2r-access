#pragma once

#include "play_lifecycle.h"

#include <cstdint>

// The act key: what it does with the current target, by what that is (CurrentTarget::ForUse). It holds
// nothing: the walk to it is MovementService's, the blow CombatService's. UI thread only.
namespace D2RAccess::ActService {
// `inPlace`: an enemy is struck from where the character stands; for anything else it changes nothing.
void Begin(const Play::Lifecycle& state, bool inPlace, uint64_t now);
}
