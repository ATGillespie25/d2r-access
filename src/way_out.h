#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"

#include <cstdint>

// When a way out was last used, by whichever of our ways: the state warp_guard.h decides over.
namespace D2RAccess::WayOut {
// `target` is a way out, and another is still being taken: it must not be used yet. UI thread.
bool Busy(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now);
// The game was told to use `target`. Nothing unless it is a way out.
void Used(const EntityRadar::Entity& target, uint64_t now);
// The one used is no longer being taken: another game, or ActWatch had an answer to it. Any thread.
void Forget();
}
