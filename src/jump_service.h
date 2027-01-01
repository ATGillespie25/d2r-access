#pragma once

#include "jump.h"
#include "known_ground.h"
#include "map_survey.h"
#include "collision_world.h"
#include "play_command.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <vector>

// The jump keys in the game: each press makes the next thing of its kind the current target and says
// it, or that there is none. The character stays where it is. UI thread only. docs/current-target.md
namespace D2RAccess::JumpService {
void Register(const D2RL::PluginContext* context);
// Carries out the command of a jump key; any other is nothing to it.
void Run(const Play::Lifecycle& state, Play::Command command);
// `delta` 1 outward, -1 back. Always speaks; false when nothing was chosen, and the target is as it was.
bool Step(const Play::Lifecycle& state, Jump::Kind kind, int delta);
// The nearest, whatever was heard before and even when it is the target already; a step then goes on from it.
bool Nearest(const Play::Lifecycle& state, Jump::Kind kind);
// The unexplored places as H goes through them, and the rooms among all the level's that a walk can enter
// now, none when walks are not limited. False when they could not be looked for.
bool Unexplored(const Play::Lifecycle& state, std::vector<MapSurvey::Landmark>& places, KnownGround::Ids& enterable);
// The next H names this room first, then goes on in the usual order; dropped by that press, on another
// level, and when something else is chosen.
void Suggest(const Play::Lifecycle& state, uint64_t room);
// The enemy S said to cut through: the next plain Tab names it first, once. Dropped by Shift+Tab and Ctrl+Tab, when
// that enemy is gone, another target is chosen, the player is more than a few subtiles from `player`, on another
// level, and by Withdraw.
void Offer(const Play::Lifecycle& state, uint32_t enemy, CollisionWorld::Position player);
void Withdraw(); // S has found a way
void OfferInstead(uint32_t enemy); // another of the same name stands in the way now; nothing where no offer stands
void Reset() noexcept;
}
