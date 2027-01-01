#pragma once

#include <cstdint>

// A key that went down and that the loader never reported. SEEN 2026-12-27: a key held as the level changed, or as a
// conversation took the keyboard, had its next press swallowed, six times out of six; one let go up to 35 ms before
// "Loading" had it too, three times out of sixteen. INFERRED: the loader misses the release, and takes the next press for
// a repeat. Pure, unit-tested (tests/missed_press_tests.cpp), one Key for each key code. docs/keyboard-keys.md#a-press-the-loader-swallows
namespace D2RAccess::MissedPress {
inline constexpr uint64_t GraceMs = 50;   // Policy: how long the loader may take to report a press
inline constexpr uint64_t BeforeMs = 100; // Policy: a report this long before the look that sees the key down is of that press
inline constexpr int GraceLooks = 2;      // and as many looks, for a slow update
inline constexpr uint64_t LetGoMs = 150;  // Policy: a release this long before the change may be missed too; 70 were seen, an update's length in it
inline constexpr int LetGoLooks = 2;      // or as many looks before it: the update that loads a level can be slow

struct Look {
	uint64_t ms = 0;
	bool down = false;
	bool plays = false;    // the keys act on the world (KeyBindings::Plays)
	bool broke = false;    // another level, or play ended, since the last look
	bool deaf = false;     // the loader reports nothing here, so that explains it: before a game starts
	bool reported = false; // the loader reported a press that counts since the last look
	bool describing = false; // the describe key is down or its press is not over (play_requests.h)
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
		// A press made up later means what it meant as it went down.
		if (edge) describing_ = look.describing;
		if (look.broke && (down_ || LetGoLately(look.ms))) suspect_ = true;
		if (sinceUp_ < LetGoLooks) ++sinceUp_;
		if (down_ && !look.down) {
			reported_ = 0; // that report was of the press now over
			upAt_ = look.ms;
			sinceUp_ = 0;
		}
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
		const bool missed = suspect_ || look.deaf;
		suspect_ = false;
		return missed ? Found::Missed : Found::Unreported;
	}
	// Whether the describe key was down as this key was last seen to go down.
	bool Describing() const { return describing_; }
	// When the key was last seen to have come up; 0 for never.
	uint64_t UpAt() const { return upAt_; }
private:
	bool LetGoLately(uint64_t now) const { return upAt_ && (now - upAt_ <= LetGoMs || sinceUp_ < LetGoLooks); }

	bool down_ = false, plays_ = false, suspect_ = false, describing_ = false;
	uint64_t reported_ = 0, since_ = 0, upAt_ = 0;
	int sinceUp_ = 0; // looks since then
	int looks_ = 0; // since a press nobody has reported yet; 0 for none
};
}
