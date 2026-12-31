#pragma once

#include <algorithm>
#include <cstdint>

// How long an order that nothing came of may still be answered. The game never says that nothing is coming, but on its
// host it has handled an order before the next turn of its own thread, and shows the outcome in the update after
// (docs/answer-times.md, B). So a refusal is a turn and two looks without the outcome. A guest sees no turns: there the
// time decides, unless the holder knows by itself that the game takes no such order. Pure; each holder watches for its own outcome.
namespace D2RAccess {
// What a wait is measured by. `turns` counts only while `host`. GameTurns::Clock reads it.
struct AnswerClock { uint64_t ms = 0; bool host = false; uint64_t turns = 0; };

class AnswerWait {
public:
	// What was given: an order, sent as we gave it, or a click that has just come up, which the game takes in its next update.
	enum class Given : uint8_t { Order, Click };
	// The game has taken a click after this many looks and this long. Nothing signals it. A look is an update at the most,
	// and an update is as long as the player's screen makes it, so both are asked for: 30 ms is two updates at 60 a second.
	static constexpr unsigned ClickLooks = 2;
	static constexpr uint64_t ClickMs = 30;
	// ... and shown what came of an order it has handled. Measured: in the same update for items, up to two later for points.
	static constexpr unsigned ShownLooks = 2;
	static constexpr uint64_t ShownMs = 30;
	// Policy: a host whose game makes no turns, paused or stuck, still gets an answer. A wrong refusal is worse than a late one.
	static constexpr uint64_t NoTurnsMs = 3000;

	void Start(Given given, const AnswerClock& now) { *this = {}; given_ = given; since_ = now.ms; }
	// One look, at most one an update, at which the outcome isn't there. True when none is coming any more.
	// `guestMs`: how long a guest waits. `known`: the holder knows that the game sends no such order, so no answer has to come back.
	bool Over(const AnswerClock& now, uint64_t guestMs, bool known = false) {
		++looks_;
		hosted_ |= now.host;
		const uint64_t passed = now.ms - since_;
		const bool sent = given_ == Given::Order || (looks_ >= ClickLooks && passed >= ClickMs);
		// Turns count from here: one under way as the order left may have been over before it came.
		if (sent && now.host && !counting_) { counting_ = true; from_ = now.turns; }
		if (!handled_ && sent && (known || (counting_ && now.turns != from_))) { handled_ = true; handledAt_ = now.ms; handledLook_ = looks_; }
		if (handled_) return looks_ - handledLook_ >= ShownLooks && now.ms - handledAt_ >= ShownMs;
		return looks_ > ClickLooks + ShownLooks && passed >= (hosted_ ? (std::max)(guestMs, NoTurnsMs) : guestMs);
	}

private:
	uint64_t since_ = 0, from_ = 0, handledAt_ = 0;
	unsigned looks_ = 0, handledLook_ = 0;
	Given given_ = Given::Order;
	bool counting_ = false, handled_ = false, hosted_ = false;
};
}
