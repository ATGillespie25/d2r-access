#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The one place an enemy's "Dead, X" is worded and said, and the watch for the death of the enemy last struck at
// when no fight is running to notice it (kill_watch.h). A boss's life has words of its own (boss_life_service).
// UI thread only.
namespace D2RAccess::KillNotice {
inline constexpr const char* Kind = "fight"; // the news of a death, for the answers that take it over
// Why it is being said: noticed by itself it waits its turn; the end of an order cuts in; so does the answer to a key
// that asks about that enemy, which may say it again.
enum class By { Itself, Order, Key };
// "Dead, Fallen", once, whoever notices first.
void Died(uint32_t id, const std::string& name, By by);
// For a line that words the death itself: whether it may, and it counts as told. `asked`: as By::Key.
bool Claim(uint32_t id, const std::string& name, bool asked);
void Register(const D2RL::PluginContext* context);
// The game was given a strike at `enemy`, by any key.
void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now);
// What became of this enemy has been said, by whoever noticed: it is not said here any more.
void Said(uint32_t id);
// Whether it was said a moment ago. For a part that would tell of it unasked; a key asking about it is answered.
bool Told(uint32_t id);
void Clear() noexcept; // another level, or a fault
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
}
