#pragma once

#include "answer_wait.h"

#include <D2RLPlugin/api.h>

#include <atomic>
#include <cstdint>

// Counts the turns of the game's own thread, the one that handles what players order. A turn is counted only when
// somebody has asked for it, so whoever waits asks in each update and compares counts. A guest has no such thread:
// every question is refused there. docs/answer-times.md
namespace D2RAccess::GameTurns {
namespace Detail { inline std::atomic<uint64_t> g_count{0}; }

// Asks for the next turn to be counted, once however often it is called. False when the game does not run on this
// computer or can't be asked now. UI thread.
bool Ask(const D2RL::PluginContext* context);
// Turns counted since the start. It never goes back. Any thread.
inline uint64_t Count() { return Detail::g_count.load(); }
// Asks, and says what the time and the count are now: for whoever waits for an answer, once in each update. UI thread.
AnswerClock Clock(const D2RL::PluginContext* context);
// What was asked for is not waited for any more, and does not count if it still comes. A change of game drops the
// question, and without this none would be asked again. Ask sees a change of session itself. UI thread.
void Forget();
}
