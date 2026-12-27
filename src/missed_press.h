#pragma once

#include <cstdint>

// A key that went down and that the loader never reported. SEEN 2026-12-27, six times out of six: a key still held as the
// level changed, or as a conversation took the keyboard, had its next press swallowed. INFERRED: the loader misses the
// release, and takes the next press for a repeat. Pure, unit-tested (tests/missed_press_tests.cpp), one Key for each key
// code. docs/keyboard-keys.md#a-press-the-loader-swallows
namespace D2RAccess::MissedPress {
inline constexpr uint64_t GraceMs = 50;   // Policy: how long the loader may take to report a press
inline constexpr uint64_t BeforeMs = 100; // Policy: a report this long before the look that sees the key down is of that press
inline constexpr int GraceLooks = 2;      // and as many looks, for a slow update

struct Look {
	uint64_t ms = 0;
	bool down = false;
	bool plays = false;    // the keys act on the world (KeyBindings::Plays)
	bool broke = false;    // another level, or play ended, since the last look
	bool reported = false; // the loader reported a press that counts since the last look
};
enum class Found : uint8_t {
	None,
	Missed,     // to be carried out as if it had been reported
	Unreported, // nothing explains it, so it may be no press of ours: only logged
	Unplayed,   // it went down while the keys do not play: reported or not
};

class Key {
public:
	Found Next(const Look& look) {
		const bool edge = look.down && !down_, played = plays_;
		if (look.broke && down_) suspect_ = true;
		if (down_ && !look.down) reported_ = 0; // that report was of the press now over
		down_ = look.down;
		plays_ = look.plays;
		if (look.reported) {
			reported_ = look.ms;
			looks_ = 0;
			suspect_ = false;
		}
		if (edge && !look.plays) return Found::Unplayed;
		// One that went down as the keys began to play may have been meant for what was up before.
		if (edge && played && !(reported_ && look.ms - reported_ < BeforeMs)) {
			since_ = look.ms;
			looks_ = 1;
			return Found::None;
		}
		if (!looks_) return Found::None;
		if (!look.plays) { looks_ = 0; return Found::None; }
		if (++looks_ <= GraceLooks || look.ms - since_ < GraceMs) return Found::None;
		looks_ = 0;
		const bool missed = suspect_;
		suspect_ = false;
		return missed ? Found::Missed : Found::Unreported;
	}
private:
	bool down_ = false, plays_ = false, suspect_ = false;
	uint64_t reported_ = 0, since_ = 0;
	int looks_ = 0; // since a press nobody has reported yet; 0 for none
};
}
