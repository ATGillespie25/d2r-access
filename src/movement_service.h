#pragma once

#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <vector>

// The one owner of what the character is doing: walks to the target, uses and retreats.
// Its orders go to the game by walk_orders.h. UI thread only, unless said.
namespace D2RAccess::MovementService {
using Play::Lifecycle;

enum class Mode { Idle, Walk, Interact, Explore, Retreat, Fight };

void Register(const D2RL::PluginContext* context);
void Reset();
// Stops what is under way, says nothing and allocates nothing.
void CancelAfterFault(bool halt) noexcept;

Mode CurrentMode();
// Ends what is under way; `halt` also stops the character where it stands.
void End(const char* reason, bool halt);
// A fight has the character from here on: its steps are CombatService's, in the mode's turn (Due).
void StartFight();
// Whether what is under way looks again in this update.
bool Due(uint64_t now);
// False, and said, when the game's own commands are not available.
bool Ready();
// Ids of the rooms of this level a walk to unexplored ground gave up on.
const std::vector<uint64_t>& GivenUp();

// ---- what a command begins ----
void BeginWalk(const Lifecycle& state);
void BeginUse(const Lifecycle& state);
void BeginRetreat(const Lifecycle& state);

// ---- every update, in this order ----
void CarryWalk(const Lifecycle& state, uint64_t now); // at a level change, before EnterLevel
void EnterLevel();
void Sweep(const Lifecycle& state, uint64_t now);
void Sent(const Lifecycle& state, uint64_t now);
void WalkOn(const Lifecycle& state, uint64_t now);
void Walk(const Lifecycle& state, uint64_t now); // every mode but a fight's, when Due

// A way out used is no longer being taken: another game. Any thread.
void ForgetWarp();

// Settings, any thread.
bool RetreatWay(); // Ctrl+S retreat-direction
void SetRetreatWay(bool on);
}
