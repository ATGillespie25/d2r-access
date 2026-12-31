#pragma once

#include <D2RLPlugin/api.h>

// What the game shows of an answer, and when: in test mode one line in the log for each thing that differs from the
// update before, read apart from the services that speak of it, so that their own waiting can be told from the game's.
// It also closes each update's count for Stopwatch and says every five seconds how many turns the game's thread made.
// docs/answer-times.md
namespace D2RAccess::AnswerLog {
// After every service has had its turn. Without test mode it does nothing.
void Tick(const D2RL::PluginContext* context);
}
