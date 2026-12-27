#pragma once

#include <cstdint>

// When a class clicked during character creation is said to be chosen, and how. Pure. docs/keyboard-play.md
namespace D2RAccess::ClassChoice {
// Policy: MEASURED 2026-12-27, the game takes the click 100 ms after it, and the figure then walks forward for 3.6 s.
inline constexpr uint64_t LostMs = 2000; // a click not taken by then was lost

enum class Word : uint8_t { Wait, Chosen, Lost };
struct Outcome { Word word = Word::Wait; bool interrupt = false; };
// `taken`: the figure steps forward or stands there. `here`: the cursor is still on it; gone on, to the name box
// say, the player is not interrupted there.
constexpr Outcome Of(bool taken, bool here, uint64_t sinceMs) {
	if (taken) return {Word::Chosen, here};
	return sinceMs >= LostMs ? Outcome{Word::Lost, here} : Outcome{};
}
}
