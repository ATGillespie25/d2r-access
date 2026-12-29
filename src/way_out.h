#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// The ways out the mod takes: when the last one was used, whether another may be yet (warp_guard.h), and what the use
// is of that waits until it may (waiting_order.h). UI thread only, unless said. docs/keyboard-actions.md
namespace D2RAccess::WayOut {
void Register(const D2RL::PluginContext* context);

// The game was just told to take one.
void Used(uint64_t now);
// The one used is not being taken after all: another game, or ActWatch had an answer to it. Any thread.
void Forget();
// `target` is a way out, and must not be used yet.
bool Busy(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now);

// Has a use of `target` wait until it may be, and says so. Takes the place of one that waited before.
void Keep(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now);
// The one that waited was dropped: a line for the log. `reason` is one of those of docs/speech-design.md, section 7.
void Dropped(const char* reason);
// Every update, out of play too. The way out waited for, when it is to be used now.
std::optional<EntityRadar::Entity> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);
}
