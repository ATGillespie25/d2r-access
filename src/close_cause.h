#pragma once

#include "patience.h"

#include <cstdint>

// Whether a window that shut did so for a key of the player's, who then needs no word of it. UI thread.
// docs/speech-design.md 10.7
namespace D2RAccess::CloseCause {
// What the game does for a click is done as it has the release, which MenuMouse sees. Of a key nothing tells that the game
// has had it, and nothing in the message says what closed the window. So a window shuts for the key when it does so this
// soon after: for over a thousand windows in test games the message came in the same update or the next, within 57 ms and
// on an overloaded computer 144 (2026-12-31). The rest is room for a slower update and for a host far away.
inline constexpr int NearUpdates = 3;
inline constexpr uint64_t NearMs = 250;

class Watch {
public:
	// Each update. `acts`: a key or a button went down, or a click of the mod's is under way.
	void Update(bool acts, uint64_t now) {
		if (acts) { near_ = true; patience_.Begin(now); }
		else if (near_ && patience_.Over(now)) near_ = false;
	}
	bool Near() const { return near_; }
private:
	bool near_ = false;
	Patience patience_{NearUpdates, NearMs};
};

// After the input of the update was read.
void Tick(uint64_t now);
bool ByKey();
}
