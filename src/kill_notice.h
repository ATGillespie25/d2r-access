#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The one place an enemy's death is worded and said, and the watch for the death of the enemy last struck at
// when no fight is running to notice it (kill_watch.h).
// UI thread only.
namespace D2RAccess::KillNotice {
// Whoever notices first. Unasked it is a fact of news, told as "Killed Fallen", as "Dead" when the enemy's name was the
// last thing said, and of the last enemy as "No enemies". `asked`: a key asks about that enemy, and the answer is
// "Dead, Fallen", told before or not.
void Died(const EntityModel::Entity& enemy, bool asked);
// For a line that tells of the death itself: whether it may, and it counts as told.
bool Claim(const EntityModel::Entity& enemy, bool asked);
// A champion, a unique or a boss, whose death is a line of its own.
bool Elite(const EntityModel::Entity& enemy);
// "No enemies", should that still be so when it can be told: nobody on screen, nor the living enemy the player chose.
void NoteNone();
// The same as the answer to a key, which tells the deaths before it too.
void SayNone();
// A pack is dead: "Pack dead", or "No enemies" when none are left as it is told. The second is its answer to a key.
void NotePackDead();
void SayPackDead();
// Such an answer has been said as part of another line.
void NoneTold();
void Register(const D2RL::PluginContext* context);
// The game was given a strike at `enemy`, by any key.
void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now);
// What became of this enemy has been said, by whoever noticed: it is not said here any more.
void Said(uint32_t id);
// Whether that was so and it has not been seen alive since. For a part that would tell of it unasked; a key asking about
// it is answered.
bool Told(uint32_t id);
// The enemy last struck at lies dead, as the last look at the world has it, and nobody has noticed yet: this looks a few times
// a second. What is only new waits for it (News::Calm).
bool Unnoted();
// The player chose this enemy, or was told of it: it is alive, raised by a shaman it may be, and its next death is another.
void Alive(uint32_t id);
// An enemy has died since the player was last told that none is left: the act key says so before it takes anything else.
bool OwesNone();
// The player has been told, or turned to something other than an enemy.
void NoneSettled() noexcept;
void Clear() noexcept; // another level, or a fault
void Tick(const Play::Lifecycle& state, uint64_t now); // every update in play
}
