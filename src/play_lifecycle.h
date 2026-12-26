#pragma once

#include <cstdint>

namespace D2RAccess::Play {
// The game and level the player is in, as the loader's events last told KeyboardService, which owns
// the one that counts (KeyboardService::State). Everything else is handed a copy for one update.
struct Lifecycle { bool ready = false; uint32_t player = 0; uint64_t session = 0, levelChangedMs = 0; int level = 0, cameFrom = 0, revision = 0; };
}
