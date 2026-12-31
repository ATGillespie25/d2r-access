#pragma once

#include "act_outcome.h"
#include "entity_model.h"
#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// Watches the one order last given to the game for a sign that it was carried out, by act_outcome.h, and
// says what came of it. Begins nothing and moves nobody. UI thread only.
namespace D2RAccess::ActWatch {
void Register(const D2RL::PluginContext* context);
// An order to do something with `entity` has just been given. It replaces the one watched before. `cast`: it was a skill
// cast at it from where the character stands (ActOutcome::OfCast).
// `gold`: what the player had when they set out for a pile, which the game may pick up before any order is sent; below 0 to read it now.
void Start(const Play::Lifecycle& state, const EntityModel::Entity& entity, uint64_t now, bool cast = false, int gold = -1);
// A walk or an order is after a pile of gold, whose own line will tell the sum.
bool PursuesGold();
// A Teleport or a leap has just been cast from `from`: `still` is said when it moves the player nowhere. Those cast again from
// the same spot, by a held key say, are judged together, in the first one's time.
void StartHop(const Play::Lifecycle& state, std::string name, std::string still, CollisionWorld::Position from, uint64_t now);
// What came of a hop is still to be seen.
bool OwesHop();
// Nothing more is said of the order: another is about to be given, or something else has told its end. That a walk or a
// fight is over is no reason by itself. `reason` is one of those of docs/speech-design.md, section 7, for the log.
void Cancel(const char* reason) noexcept;
// The same, for a walk by a held key. A hop goes on being watched: the player who walked off did move, and who could not is told.
void CancelForWalk(const char* reason) noexcept;
// An order was given and nothing was said of it yet, and a walk would cut it short or hide its sign: no hop.
bool Owes();
// How many times "Refused" was said, or that a hop moved nobody: a held key that hears one stops.
unsigned Refusals();
// The same, of an order on this thing.
bool Owes(const EntityModel::Entity& entity);
// A teleport pad has sent the character.
void Jumped();
// Every update, before what a change of level puts an end to.
void Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);
void Reset() noexcept;
}
