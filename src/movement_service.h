#pragma once

#include "entity_model.h"
#include "feature_report.h"
#include "play_lifecycle.h"
#include "walk_leg.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <vector>

// The one owner of what the character is doing: walks to the target, uses and retreats.
// Its orders go to the game by walk_orders.h. UI thread only, unless said.
namespace D2RAccess::MovementService {
using Play::Lifecycle;

enum class Mode { Idle, Walk, Interact, Explore, Retreat, Fight, Steer }; // Fight: the walk up to the enemy too; Steer: W or S is held

void Register(const D2RL::PluginContext* context);
void Reset();
// Stops what is under way, says nothing and allocates nothing.
void CancelAfterFault(bool halt) noexcept;

Mode CurrentMode();
// Something has the character, or a walk is about to go on past a level only passed through.
bool Underway();
// It is on its way to a pile of gold.
bool HeadsForGold();
// Ends what is under way; `halt` also stops the character where it stands. What came of an order already given to the
// game is still told: whoever gives the next one, or knows better, cancels that (ActWatch::Cancel).
void End(const char* reason, bool halt);
// A fight has the character from here on: its steps are CombatService's, in the mode's turn (Due).
void StartFight();
void StartSteer(); // the same for a key that walks while held: SteerService's
// The one walk to a thing. Who takes the character Starts it, so that nothing is left of the last one's; End stops it.
WalkLeg::Walk& Leg();
// Every update: an order the game drops in the middle of a blow (BodyState), or of a cast, is none the ground refused.
void Attend(bool casting, uint64_t now);
// Whether what is under way looks again in this update: once something it goes by has changed (LookDue). `early`: the last look
// had an order to give, and the character is free for it now. Ends it when the player has died.
bool Due(uint64_t now, bool early);
// False, and said, when the game's own commands are not available.
bool Ready(FeatureReport::Group group = FeatureReport::Group::Walking);
// Whether an arrow pressed after it ends what is under way and steps instead: all but a fight whose key is held. A
// single blow (`striking`) has no key to let go of, so the arrow ends its walk up. When: SteerHold::Hold::Arrows.
constexpr bool ArrowsEnd(Mode mode, bool striking) { return mode != Mode::Fight || striking; }
// Ids of the rooms of this level a walk to unexplored ground gave up on.
const std::vector<uint64_t>& GivenUp();

// ---- what a command begins ----
void BeginWalk(const Lifecycle& state);
// `usePad`: a teleport pad on the way is used when the character already stands beside it.
void WalkTo(const Lifecycle& state, const EntityModel::Entity target, bool usePad);
// Walks up to a thing and uses it. `reachable`: a way to it on the loaded floor is known already.
void Use(const Lifecycle& state, const EntityModel::Entity target, bool reachable);
// To an enemy off the screen, to strike it: true when the fight has the character, and Walk takes it there. Else it can't be
// got to on foot: it goes to the teleport pad that leads there, or says that there is no way.
bool SetOutToStrike(const Lifecycle& state, const EntityModel::Entity enemy);
void BeginRetreat(const Lifecycle& state);

// ---- every update, in this order ----
void CarryWalk(const Lifecycle& state, uint64_t now); // at a level change, before EnterLevel: ends what was under way
void EnterLevel();
void Sweep(const Lifecycle& state, uint64_t now);
void WalkOn(const Lifecycle& state, uint64_t now);
// Every mode but W's and S's, when Due, and of a fight what SetOutToStrike began: its enemy, once that is on screen and can be
// walked to. From there on the way is CombatService's.
std::optional<EntityModel::Entity> Walk(const Lifecycle& state, uint64_t now);

// Settings, any thread.
bool RetreatWay(); // Ctrl+S retreat-direction
void SetRetreatWay(bool on);
}
