#pragma once

#include "play_lifecycle.h"
#include "tutorial.h"
#include "tutorial_offer.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>

// Whose tutorial it is, and whether it is offered: decided once per game, after a question for a fresh character.
namespace D2RAccess::TutorialService {
// The game's arrival news -- the area's name, an NPC near, the new places -- came
// 0.5 to 4.5 s after the player was ready, and the area's name cut the welcome off
// (MEASURED 2026-10-21). The first message waits past most of it, and every message
// waits for other speech to pause, so it is queued behind what is said, not cut by it.
inline constexpr uint64_t ArrivalMs = 3000;
// After the question's answer and its sound, what comes next -- the welcome, or the words that
// close it and then the game's news -- waits a moment, so neither is cut (the user, 2026-11-02).
inline constexpr uint64_t AnsweredMs = 1000;

struct Character { std::string name, key; };
// The game's own character; empty until the game was decided.
const Character& Who();
void ForgetCharacter();

// Once per game: the step to go on at of the character's record, else a fresh level 1 character playing alone
// is asked first (Question).
std::optional<Tutorial::Step> Decide(const D2RL::PluginContext* context, const Play::Lifecycle& state);
void DecideAgain();

// The question before the tutorial (docs/tutorial.md): asked once the arrival's news has paused,
// as the welcome was. The answer on the tick it is given, None on every other: yes is for the caller to begin
// the tutorial, "never" to turn its switch off, which the settings file keeps (on again, the question returns).
TutorialOffer::Reply Question(const D2RL::PluginContext* context, uint64_t now);
// It waits for its moment, is open, or its closing words are being said.
bool Asking();
void DropQuestion();
}
