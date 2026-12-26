#pragma once

#include "play_lifecycle.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Every order to walk, whoever gives it: the walks, a fight's steps and the arrows'. One the character
// does not move on is noticed here, and what is left of a dead stamp on the game's map is taken off it.
// UI thread only.
namespace D2RAccess::WalkOrders {
using Play::Lifecycle;

// How long an order the character does not move on is given before it counts as stuck, and how often
// the markers round it are looked for meanwhile.
inline constexpr uint64_t StuckMs = 1000;

void Register(const D2RL::PluginContext* context);
void Dropped(); // the character cannot act: the last order was lost, not refused by the ground
void EnterLevel();
// False when the game did not take the order.
bool Order(const Lifecycle& state, const Radar::World& world, Radar::Position order, uint64_t now);
// Alt+R and Ctrl+S `run`: whether the orders are to run. The game's own switch is not read here: it
// tells what a click of the mouse does, and these orders say it for themselves. Any thread.
bool Runs();
void SetRuns(bool on);
// Takes markers no unit stands on any more off the game's map; `beside`: those round the character.
void TakeOffMarkers(const Lifecycle& state, const Radar::World& world, bool beside);
// Log only, no change to the walk: an order the character did not move on is
// given again unchanged, and the game's own flags of each cell on the straight
// line to it are logged, to find what the game will not walk that our map
// calls open (2026-09-28: 5791,4784 refused three times from 5807,4783 in the camp).
void LogStall(const Radar::World& world, Radar::Position order);
}
