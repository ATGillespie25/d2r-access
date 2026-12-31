#pragma once

#include "async_log.h"
#include "game_turns.h"
#include "test_mode.h"

#include <atomic>
#include <chrono>
#include <cstdint>

// When something happened, for measuring how long the player waits: in milliseconds since the start, by update of the mod
// and by turn of the game's thread. The log's own times are those of writing it down. Test mode only: without it nothing
// is logged. tools/background_run/answer_times.py reads the lines. docs/answer-times.md
namespace D2RAccess::Stopwatch {
namespace Detail {
inline std::atomic<unsigned> g_update{0};
inline const std::chrono::steady_clock::time_point g_start = std::chrono::steady_clock::now();
}
struct Moment { double ms = 0; unsigned update = 0; uint64_t turn = 0; };

// Any thread.
inline Moment Now() noexcept {
	return {std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Detail::g_start).count(), Detail::g_update.load(), GameTurns::Count()};
}
// "[measure] speech at=1234.5 update=77 turn=31". `what` is a word or two and never what somebody typed.
inline void Mark(const D2RL::PluginContext* context, const char* what, const Moment& moment = Now()) noexcept {
	if (TestMode::On()) AsyncLog::InfoF(context, "[measure] %s at=%.1f update=%u turn=%llu", what, moment.ms, moment.update, static_cast<unsigned long long>(moment.turn));
}
// The end of an update. AnswerLog's alone.
inline void NextUpdate() noexcept { ++Detail::g_update; }
}
