#pragma once

#include <cstdint>
#include <optional>
#include <utility>

namespace D2RL { struct PluginContext; }

// Gold that the box for an amount was confirmed for. The box closes at once and the game's answer comes later, so what
// the player carries is not read before it has changed: "7 gold" was said, and then "5 gold" (2026-12-30).
// docs/inventory.md#gold
namespace D2RAccess::GoldMoved {
class Wait {
public:
	// A wait for the server's answer, as long as for an item (InventoryMoves::Watch::GoneMs): the game sends nothing when it refuses.
	static constexpr uint64_t AnswerMs = 1500;
	// `carried`: before it moves, below 0 when that cannot be read. `typed`: false for an amount of nothing, which moves none.
	constexpr void Confirmed(int carried, bool typed, uint64_t now) {
		if (carried >= 0 && typed) { before_ = carried; since_ = now; }
	}
	constexpr bool Owes() const { return before_.has_value(); }
	// By how much what is carried has changed; nothing while that is waited for, and after a wait in vain.
	constexpr std::optional<int> Update(int carried, uint64_t now) {
		if (!before_) return {};
		if (carried >= 0 && carried != *before_) return carried - *std::exchange(before_, std::nullopt);
		if (now - since_ >= AnswerMs) before_.reset();
		return {};
	}
private:
	std::optional<int> before_;
	uint64_t since_ = 0;
};

// The game's order to move the amount in the box, before the box closes.
void Confirmed();
// Every update, before what is in focus is read: what came of it. Gold put in the stash is told by InventoryArrivalService.
void Tick(const D2RL::PluginContext* context);
// The answer is still to come: what is carried, and lies in the stash, is not read before it.
bool Owes();
}
