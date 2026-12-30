#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The one place an enemy's death is worded and said, and the watch for the death of the enemy last struck at
// when no fight is running to notice it (kill_watch.h). A boss's life has words of its own (boss_life_service).
// UI thread only.
namespace D2RAccess::KillNotice {
inline constexpr const char* Kind = "fight"; // the news of a death, and what else a fight tells
// Once, whoever notices first: "Killed Fallen", which waits its turn and can't be taken for a word on the enemy named
// before it. `asked`: a key asks about that enemy, and the answer is "Dead, Fallen", told before or not.
void Died(uint32_t id, const std::string& name, bool asked);
// For a line that words the death itself: whether it may, and it counts as told.
bool Claim(uint32_t id, const std::string& name, bool asked);
void Register(const D2RL::PluginContext* context);
// The game was given a strike at `enemy`, by any key.
void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now);
// What became of this enemy has been said, by whoever noticed: it is not said here any more.
void Said(uint32_t id);
// Whether it was said a moment ago. For a part that would tell of it unasked; a key asking about it is answered.
bool Told(uint32_t id);
// An enemy's end was told less than a moment ago: a press now was likely meant for it.
bool JustKilled();
void Clear() noexcept; // another level, or a fault
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
}
