#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Says the death of the enemy last struck at when no fight is running to say it (kill_watch.h).
// UI thread only.
namespace D2RAccess::KillNotice {
void Register(const D2RL::PluginContext* context);
// The game was given a strike at `enemy`, by any key.
void Struck(const Play::Lifecycle& state, const EntityRadar::Entity& enemy, uint64_t now);
// A fight has said what became of its enemy: nothing more is said of it.
void Said() noexcept;
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
}
