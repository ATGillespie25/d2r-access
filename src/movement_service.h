#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace D2RAccess::SteerHold { enum class Body : uint8_t; }

// The one owner of what the character is doing: walks to the target, uses and retreats.
// Its orders go to the game by walk_orders.h. UI thread only, unless said.
namespace D2RAccess::MovementService {
using Play::Lifecycle;

enum class Mode { Idle, Walk, Interact, Explore, Retreat, Approach, Fight, Steer, Click }; // Approach: to an enemy, to strike it; Steer: W or S is held; Click: the game walks up by itself

void Register(const D2RL::PluginContext* context);
void Reset();
// Stops what is under way, says nothing and allocates nothing.
void CancelAfterFault(bool halt) noexcept;

Mode CurrentMode();
// Something has the character, or a walk is about to go on past a level only passed through.
bool Underway();
// Ends what is under way; `halt` also stops the character where it stands.
void End(const char* reason, bool halt);
// A fight has the character from here on: its steps are CombatService's, in the mode's turn (Due).
void StartFight();
void StartSteer(); // the same for a key that walks while held: SteerService's
void StartClick(); // the same for a click the game is carrying out: ClickService's
// What the character is about, told at every update: an order the game drops mid-blow is none the ground refused.
void Attend(SteerHold::Body body, uint64_t now);
// Whether what is under way looks again in this update. Ends it when the player has died.
bool Due(uint64_t now);
// False, and said, when the game's own commands are not available.
bool Ready();
// Whether an arrow pressed after it ends what is under way and steps instead: all but a fight whose key is held. A
// single blow (`striking`) has no key to let go of, so the arrow ends its walk up. When: SteerHold::Hold::Arrows.
constexpr bool ArrowsEnd(Mode mode, bool striking) { return mode != Mode::Fight || striking; }
// Ids of the rooms of this level a walk to unexplored ground gave up on.
const std::vector<uint64_t>& GivenUp();

// ---- what a command begins ----
void BeginWalk(const Lifecycle& state);
// `usePad`: a teleport pad on the way is used when the character already stands beside it.
void WalkTo(const Lifecycle& state, const EntityRadar::Entity target, bool usePad);
// Walks up to a thing and uses it. `reachable`: a way to it on the loaded floor is known already.
void Use(const Lifecycle& state, const EntityRadar::Entity target, bool reachable);
void Approach(const Lifecycle& state, const EntityRadar::Entity enemy);
void BeginRetreat(const Lifecycle& state);

// ---- every update, in this order ----
void CarryWalk(const Lifecycle& state, uint64_t now); // at a level change, before EnterLevel: ends what was under way
void EnterLevel();
void Sweep(const Lifecycle& state, uint64_t now);
void Sent(const Lifecycle& state, uint64_t now);
void WalkOn(const Lifecycle& state, uint64_t now);
// Every mode but a fight's, when Due. The enemy of an Approach, once it is on screen and can be walked
// to: the walk is over, and the rest is CombatService::Strike.
std::optional<EntityRadar::Entity> Walk(const Lifecycle& state, uint64_t now);

// The teleport pad `pad` has just been used from `player`: its jump is watched for, and said (Sent).
void WatchPad(const Lifecycle& state, const EntityRadar::Entity& pad, Radar::Position player, uint64_t now);

// Settings, any thread.
bool RetreatWay(); // Ctrl+S retreat-direction
void SetRetreatWay(bool on);
}
