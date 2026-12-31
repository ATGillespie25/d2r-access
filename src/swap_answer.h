#pragma once

#include "answer_wait.h"

#include <cstdint>
#include <optional>

// What came of a weapon swap that was asked for: the other set in use, or nothing, which is a refusal the game gives no
// word of. Pure state; weapon_swap_order.h gives the order and speaks.
namespace D2RAccess::SwapAnswer {
// Policy, for a guest alone: room for the way to the host and back. A host sees its game answer (answer_wait.h).
inline constexpr uint64_t GuestMs = 700;

// Whether to give the order at all. `striking`: a blow or a cast is under way, in which the server refuses it. A host is told
// so by the game's next turn; a guest would only find out by waiting, so there the refusal is ours, and true at once.
constexpr bool Sends(bool host, bool striking) { return host || !striking; }

enum class Answer : uint8_t { None, Changed, Refused };

class Watch {
public:
	// Ordered just now, with this set in use. Another one still unanswered stands, and each change answers one of them.
	void Ordered(bool secondSet, const AnswerClock& now) {
		if (!owed_++) from_ = secondSet;
		wait_.Start(AnswerWait::Given::Order, now);
	}
	// Once in each update after that one. A set that can't be read is no change.
	Answer Look(std::optional<bool> secondSet, const AnswerClock& now) {
		if (!owed_) return Answer::None;
		if (secondSet && *secondSet != from_) {
			from_ = *secondSet;
			--owed_;
			return Answer::Changed;
		}
		if (!wait_.Over(now, GuestMs)) return Answer::None;
		owed_ = 0;
		return Answer::Refused;
	}
	bool Owes() const { return owed_ != 0; }
	void Reset() { *this = {}; }

private:
	unsigned owed_ = 0;
	bool from_ = false;
	AnswerWait wait_;
};
}
