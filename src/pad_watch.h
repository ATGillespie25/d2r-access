#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// A teleport pad the act key used: the player's being sent is said, and where the pad put them is checked
// against where it was worked out to lead (pad_links.h). UI thread only.
namespace D2RAccess::PadWatch {
void Register(const D2RL::PluginContext* context);
// `pad` is about to be used by a character at `player`. Replaces the one watched before.
void Start(const Play::Lifecycle& state, const EntityRadar::Entity& pad, CollisionWorld::Position player, uint64_t now);
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
void Cancel() noexcept;
}
