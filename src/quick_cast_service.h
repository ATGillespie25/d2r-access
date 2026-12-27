#pragma once

#include "hold_stack.h"
#include "play_lifecycle.h"
#include "play_requests.h"
#include "skill_press.h"

#include <D2RLPlugin/api.h>

#include <optional>

// A trial, off unless Ctrl+Q or `access-actions quick on`: a skill key is given to the game as its own quick cast key, with
// the enemy it means held for what the pointer is on, and the game selects, walks up, casts, repeats and gives the
// hand back. quick_cast_keys.h decides; this is its hands in the game. UI thread only, unless said.
// docs/native-click-trial.md
namespace D2RAccess::QuickCastService {
void Register(const D2RL::PluginContext* context);
// Any thread. False when the game's function cannot be called.
bool SetEnabled(bool on);
bool Enabled();

// A key is down for the game, or the hands are not back yet: nothing else may select a skill.
bool Busy();
// A key is down for the game, or one waits for the character to be free: it has the character.
bool Down();
// Every update in play, on or off: when the last cast is over.
void Look(const SkillPress::Now& now);
// Gives the press to the game, as soon as the character is free for it. False when it is one for the skill keys' own way, and why is logged.
bool Take(const Play::HeldPress& key, const SkillPress::Now& now);
// Every update while it is on or busy. `requests`: which keys are still held. `walks`: another key moves the
// character, which lets go of all of them. The slot of a press that waited and has to go the mod's own way after all.
std::optional<int> Tick(const Play::Lifecycle& state, const Play::Requests& requests, const SkillPress::Now& now, bool walks);
// The game is told that every key came up; the hands may still have to come back.
bool LetGo() noexcept; // false when none was down
// The same, and nothing more is waited for or said.
void Clear() noexcept;
}
