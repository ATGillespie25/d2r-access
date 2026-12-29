#pragma once

#include <cstdint>

// A way out used again before the game has finished taking the first one closed the
// game (a tester, 2026-12-13: a town portal pressed twice). docs/keyboard-actions.md
namespace D2RAccess::WarpGuard {
// Which way out is to be taken. Unknown: a passage that is neither, or one that was not told apart.
enum class Way : uint8_t { Portal, Stairs, Unknown };

inline constexpr uint64_t WaitMs = 5000; // GUESS: the longest a use waits for its level change
// After a level or act change, before another way out is taken.
// READ: the server refuses a portal for 75 frames of state 0x66 after each use of one (0x58F680).
inline constexpr uint64_t PortalSettleMs = 3000;
// GUESS: the game's own click waits 500 ms after the last use (READ, 0x8B0A0 and 0x8DB00), but nothing shows that short for a guest.
inline constexpr uint64_t StairsSettleMs = 3000;
constexpr uint64_t SettleMs(Way way) {
	constexpr uint64_t Longer = PortalSettleMs > StairsSettleMs ? PortalSettleMs : StairsSettleMs;
	return way == Way::Portal ? PortalSettleMs : way == Way::Stairs ? StairsSettleMs : Longer;
}

// A way out was used at `usedMs` (0: none yet); the level or act last changed at `changedMs`.
// How long it still is until `way` may be taken.
constexpr uint64_t Left(Way way, uint64_t now, uint64_t usedMs, uint64_t changedMs) {
	if (const uint64_t settled = changedMs + SettleMs(way); changedMs && now < settled) return settled - now;
	return usedMs && changedMs < usedMs && now < usedMs + WaitMs ? usedMs + WaitMs - now : 0;
}
constexpr bool Busy(Way way, uint64_t now, uint64_t usedMs, uint64_t changedMs) { return Left(way, now, usedMs, changedMs) > 0; }
}
