#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// The ways out the mod takes: when the last one was used, whether another may be yet (warp_guard.h), and the one press of F
// kept until it may (kept_press.h). UI thread only, unless said. docs/keyboard-actions.md
namespace D2RAccess::WayOut {
void Register(const D2RL::PluginContext* context);
void Reset() noexcept;

// The game was just told to take one.
void Used(uint64_t now);
// The one used is not being taken after all: another game, or ActWatch had an answer to it. Any thread.
void Forget();
// `target` is a way out, and must not be used yet.
bool Busy(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now);

// Keeps a use of `target` until it may be, and says that it waits. Takes the place of one kept before.
void Keep(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now);
bool Waits();
// A later order, or the stop key. `reason` is one of those of docs/speech-design.md, section 7, for the log.
void Drop(const char* reason);
// Every update, out of play too. The way out kept, when it is to be used now.
std::optional<EntityRadar::Entity> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);
}
