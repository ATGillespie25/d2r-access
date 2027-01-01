#pragma once

#include "answer_wait.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

// How many of the potions the game was asked to put in the belt went there, told once all are in or no answer is
// coming any more. Pure. docs/belt.md#filling-it
namespace D2RAccess::BeltFillWatch {
// Policy: how long a guest, who sees no turns of the host's game, waits for its answer.
constexpr uint64_t GuestMs = 1000;

class Watch {
public:
	// The order has just been sent, for these items.
	void Start(std::vector<uint32_t> asked, const AnswerClock& now) {
		asked_ = std::move(asked);
		wait_.Start(AnswerWait::Given::Order, now);
	}
	bool Waits() const { return !asked_.empty(); }
	// One look, at most one an update, at what is in the belt. Nothing while it may still be filling.
	std::optional<int> Look(std::span<const uint32_t> belt, const AnswerClock& now) {
		if (asked_.empty()) return std::nullopt;
		const int in = static_cast<int>(std::ranges::count_if(asked_,
			[belt](uint32_t id) { return std::ranges::find(belt, id) != belt.end(); }));
		if (in != static_cast<int>(asked_.size()) && !wait_.Over(now, GuestMs)) return std::nullopt;
		asked_.clear();
		return in;
	}
	void Reset() { asked_.clear(); }
private:
	std::vector<uint32_t> asked_;
	AnswerWait wait_;
};
}
