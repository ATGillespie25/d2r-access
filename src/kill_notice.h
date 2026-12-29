#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Says the death of the enemy last struck at when no fight is running to say it (kill_watch.h).
// UI thread only.
namespace D2RAccess::KillNotice {
inline constexpr const char* Kind = "fight"; // the news of a death, for what queues behind it
void Register(const D2RL::PluginContext* context);
// The game was given a strike at `enemy`, by any key.
void Struck(const Play::Lifecycle& state, const EntityRadar::Entity& enemy, uint64_t now);
// What became of this enemy has been said, by whoever noticed: it is not said here any more.
void Said(uint32_t id);
// Whether it was said a moment ago. For a part that would tell of it unasked; a key asking about it is answered.
bool Told(uint32_t id);
void Clear() noexcept; // another level, or a fault
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
}
