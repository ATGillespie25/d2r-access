#pragma once

#include <cstdint>
#include <string_view>

// How long speech takes, where the screen reader can't tell, and the pause a message waits for.
namespace D2RAccess::SpeechPace {
// About a screen reader's default pace, which the tutorial's words are timed by (docs/tutorial.md).
inline constexpr uint64_t MsPerCharacter = 60;
constexpr uint64_t SpokenMs(std::string_view text) { return text.size() * MsPerCharacter; }

// A pause in speech that a message has waited out, and how long it waits for one at most
// (the tutorial's, MEASURED 2026-10-21; docs/tutorial.md).
inline constexpr uint64_t QuietMs = 1500, PatienceMs = 10000;

// Holds a message until other speech has paused `quietMs`, but `patienceMs` at most: then it
// goes in line behind what is said.
struct Pause {
	uint64_t quietMs = QuietMs, patienceMs = PatienceMs, heldSince = 0;
	// True when the message may go now; `waited` gets how long it was held when patience ran out.
	// `speaking`: the reader is still at what it was given, for a message that would cut it off.
	bool Due(uint64_t now, uint64_t lastSpoken, uint64_t* waited = nullptr, bool speaking = false) {
		if (!speaking && now - lastSpoken >= quietMs) { heldSince = 0; return true; }
		if (!heldSince) heldSince = now;
		if (now - heldSince < patienceMs) return false;
		if (waited) *waited = now - heldSince;
		heldSince = 0;
		return true;
	}
};
}
