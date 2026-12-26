#pragma once

#include "play_lifecycle.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The one owner of what the character is doing: walks to the target, uses, explores, retreats, and the
// orders all of them, a fight's and the arrows' included, give the game. UI thread only, unless said.
namespace D2RAccess::MovementService {
using Play::Lifecycle;

enum class Mode { Idle, Walk, Interact, Explore, Retreat, Fight };
enum class Picks { Everything, Items, Objects, Npcs };

// How long an order the character does not move on is given before it counts as stuck, and how often
// the markers round it are looked for meanwhile.
inline constexpr uint64_t StuckMs = 1000;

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
// Every order to walk goes through here, so one the character is stuck on is noticed.
void Order(const Lifecycle& state, const Radar::World& world, Radar::Position order, uint64_t now);
// Takes markers no unit stands on any more off the game's map; `beside`: those round the character.
void TakeOffMarkers(const Lifecycle& state, const Radar::World& world, bool beside);

// ---- what a command begins ----
void BeginWalk(const Lifecycle& state);
void BeginUse(const Lifecycle& state);
void BeginExplore(const Lifecycle& state);
void BeginRetreat(const Lifecycle& state);
void StepPick(const Lifecycle& state, int delta, Picks wanted);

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
bool ItemsApart(); // Ctrl+S items-apart
void SetItemsApart(bool on);
bool RetreatWay(); // Ctrl+S retreat-direction
void SetRetreatWay(bool on);
}
