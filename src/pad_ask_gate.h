#pragma once

#include <cstdint>

// Whether a press of the controller's A reaches the game, where on its own it would spend a skill point. It is decided
// as the game polls the pad, on the press's first poll and kept to its release, so a held A spends nothing. Pure.
// docs/menus.md#asking-first
namespace D2RAccess::PadAskGate {
enum class Mode : uint8_t {
	Off,  // nothing is asked: A is the game's
	Keep, // A would spend a point that has not been asked about, or it is not yet known what A is on
	Pass, // A reaches the game: it answers a question, or spends nothing
};
// What a poll saw while something could be asked.
struct Seen {
	bool kept = false;   // a press of A began, and was kept from the game
	bool passed = false; // or reached it
	bool other = false;  // anything else of the pad is in use
};
// One pad's A.
class Pad {
public:
	// `buttons`: what the game is about to be handed, with `a` the bit of A. `other`: another button, a stick or a
	// trigger of the pad is in use. What the game is to have.
	uint16_t Feed(uint16_t buttons, uint16_t a, bool other, Mode mode, Seen& seen) {
		const bool down = (buttons & a) != 0;
		if (down && !down_) {
			// What else is in use may be moving the focus onto another skill under this very press.
			kept_ = mode == Mode::Keep || (mode == Mode::Pass && other);
			if (mode != Mode::Off) (kept_ ? seen.kept : seen.passed) = true;
		}
		down_ = down;
		if (mode != Mode::Off && other) seen.other = true;
		return down && kept_ ? static_cast<uint16_t>(buttons & ~a) : buttons;
	}
	// The game has sent the point: the rest of this press is not its, or a held A could spend again.
	void Cut() { if (down_) kept_ = true; }
private:
	bool down_ = false, kept_ = false;
};
// The mode after a poll: what a press went through to, or moved, has to be looked at anew.
constexpr Mode After(Mode mode, const Seen& seen) { return mode != Mode::Off && (seen.other || seen.passed) ? Mode::Keep : mode; }
}
