#pragma once

#include "collision_world.h"

#include <cstdint>
#include <map>
#include <unordered_set>

// The ground that has been on the player's own screen this game, finer than the rooms walks are held to
// (known_ground.h): a room counts there once any part of it was seen, and S tells apart what lies just past
// the screen's edge. Pure logic. docs/exploration.md#ground-seen
namespace D2RAccess::SeenGround {
using CollisionWorld::Position;

class Ledger {
public:
	// A block, in subtiles a side: policy, small beside the screen and few enough to mark at each poll.
	static constexpr int Block = 4;
	// The blocks whose middle is on the screen of a player there (CombatTarget::OnScreen). Another game's are forgotten.
	void See(uint64_t session, int level, Position player);
	bool Seen(int level, Position at) const;
	void Forget(int level) { levels_.erase(level); }
	void Clear() { levels_.clear(); session_ = 0; }
private:
	uint64_t session_ = 0;
	std::map<int, std::unordered_set<uint64_t>> levels_;
};
}
