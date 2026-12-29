#pragma once

#include <cstdint>

namespace D2RAccess::Play {
// The game and level the player is in, as the loader's events last told GameSession, its only owner
// (game_session.h). Everything else is handed a copy for one update.
struct Lifecycle {
	bool ready = false;
	uint32_t player = 0;
	uint64_t session = 0, levelChangedMs = 0;
	// 0 while it is not told yet: a moment after ready, and between two acts.
	int level = 0;
	int cameFrom = 0;
	// Rises with each game joined or left, each ready player, each act and each level.
	int revision = 0;
	int revivals = 0;
	// For what starts afresh after a death as well.
	int Turns() const { return revision + revivals; }
};
}
