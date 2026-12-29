#pragma once

#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Every order to walk, whoever gives it, and every stop: so it is known here, and only here, on whose order the
// character walks. One the character does not move on is noticed here too, and what is left of a dead stamp on the
// game's map is taken off it.
// UI thread only.
namespace D2RAccess::WalkOrders {
using Play::Lifecycle;

// GUESS: how long an order the character does not move on is given before it counts as stuck, and how often
// the markers round it are looked for meanwhile. A walk gives the order again after as long (AutoWalk's stallMs, held to it in walk_orders.cpp).
inline constexpr uint64_t StuckMs = 1000;

// Who gave the last order to walk. Walk: the walks, uses and retreats of MovementService. Hold: W and S.
enum class By : uint8_t { Nobody, Walk, Fight, Hold, Arrows };

void Register(const D2RL::PluginContext* context);
void Dropped(); // the character cannot act: the last order was lost, not refused by the ground
void EnterLevel(); // the order of the level before is nobody's any more, too
// False when the game did not take the order: then whoever had the character has it still.
bool Order(By by, const Lifecycle& state, const CollisionWorld::World& world, CollisionWorld::Position order, uint64_t now);
// On whose order the character is on its way, as far as is known here: arrived, it is that one's still.
By Walking() noexcept;
// The character stands still if it is `by` that has it walking. True when that took a stop.
bool Stand(By by) noexcept;
// It stands still whoever had it walking, and though nobody did: a walk has arrived, or the stop key.
void StandStill() noexcept;
// `by` has taken the character from something that may still have it on its way, by the game's own walk up to a use
// too, which is no order of ours: from here it is by's to stop.
void Claim(By by) noexcept;
// The last order to walk is over, or nobody's to stop: a blow, a cast or a use was sent, the player died, a menu is up.
void Overtaken() noexcept;
// Alt+R and Ctrl+S `run`: whether the orders are to run. The game's own switch is not read here: it
// tells what a click of the mouse does, and these orders say it for themselves. Any thread.
bool Runs();
void SetRuns(bool on);
// Takes markers no unit stands on any more off the game's map; `beside`: those round the character.
void TakeOffMarkers(const Lifecycle& state, const CollisionWorld::World& world, bool beside);
// Log only, no change to the walk: an order the character did not move on is
// given again unchanged, and the game's own flags of each cell on the straight
// line to it are logged, to find what the game will not walk that our map
// calls open (2026-09-28: 5791,4784 refused three times from 5807,4783 in the camp).
void LogStall(const CollisionWorld::World& world, CollisionWorld::Position order);
}
