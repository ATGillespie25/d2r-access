#include "seen_ground.h"

#include "combat_target.h"

#include <cmath>

namespace D2RAccess::SeenGround {
namespace {
int BlockOf(double value) { return static_cast<int>(std::floor(value / Ledger::Block)); }
uint64_t Key(int x, int y) { return static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32 | static_cast<uint32_t>(y); }
}

void Ledger::See(uint64_t session, int level, Position player) {
	if (session != session_) { levels_.clear(); session_ = session; }
	// Neither axis of an offset on screen is longer than the screen's two halves together, halved.
	constexpr CombatTarget::Screen screen{};
	constexpr double Reach = (screen.halfWidth + screen.halfHeight) / 2;
	auto& blocks = levels_[level];
	for (int y = BlockOf(player.y - Reach); y <= BlockOf(player.y + Reach); ++y)
		for (int x = BlockOf(player.x - Reach); x <= BlockOf(player.x + Reach); ++x)
			if (CombatTarget::OnScreen(player, {(x + 0.5) * Block, (y + 0.5) * Block})) blocks.insert(Key(x, y));
}

bool Ledger::Seen(int level, Position at) const {
	const auto found = levels_.find(level);
	return found != levels_.end() && found->second.contains(Key(BlockOf(at.x), BlockOf(at.y)));
}
}
