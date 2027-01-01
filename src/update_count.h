#pragma once

#include <atomic>
#include <cstdint>

// The updates of the game's UI, counted, for a wait that is asked about more or less than once in each of them; one
// asked exactly once has Patience (patience.h). UiThreadPump counts. Any thread. docs/time-limits.md
namespace D2RAccess::UpdateCount {
namespace Detail { inline std::atomic<uint64_t> g_count{0}; }
inline void Next() { ++Detail::g_count; }
inline uint64_t Now() { return Detail::g_count.load(); }

struct Moment { uint64_t ms = 0, update = 0; };
inline Moment At(uint64_t ms) { return {ms, Now()}; }
// Whether that long and that many updates have gone by since.
inline bool Passed(const Moment& since, uint64_t now, uint64_t ms, uint64_t updates) {
	return now >= since.ms && now - since.ms >= ms && Now() - since.update >= updates;
}
}
