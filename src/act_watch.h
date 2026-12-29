#pragma once

#include "act_outcome.h"
#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Watches the one order last given to the game for a sign that it was carried out, by act_outcome.h, and
// says what came of it. Begins nothing and moves nobody. UI thread only.
namespace D2RAccess::ActWatch {
void Register(const D2RL::PluginContext* context);
// An order to do something with `entity` has just been given. It replaces the one watched before. `cast`: it was a skill
// cast at it from where the character stands (ActOutcome::OfCast).
void Start(const Play::Lifecycle& state, const EntityRadar::Entity& entity, uint64_t now, bool cast = false);
// Nothing more is said of the order: another is about to be given, or something else has told its end. That a walk or a
// fight is over is no reason by itself. `reason` is one of those of docs/speech-design.md, section 7, for the log.
void Cancel(const char* reason) noexcept;
// An order was given and nothing was said of it yet.
bool Owes();
// How many times "Refused" was said: a held key that hears one stops.
unsigned Refusals();
// The same, of an order on this thing.
bool Owes(const EntityRadar::Entity& entity);
// A teleport pad has sent the character.
void Jumped();
// Every update, before what a change of level puts an end to.
void Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);
void Reset() noexcept;
}
