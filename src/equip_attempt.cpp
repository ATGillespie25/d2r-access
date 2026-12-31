#include "equip_attempt.h"

namespace D2RAccess::EquipAttempt {

void Tracker::Press(uint32_t held) {
	item_ = held;
	up_ = false;
}

bool Tracker::Update(std::optional<uint32_t> held, bool down, const AnswerClock& now, bool known) {
	if (!item_ || !held) return false;
	// Placed, swapped or dropped: the hand changed, so the game answered.
	if (*held != item_) { item_ = 0; return false; }
	if (down) { up_ = false; return false; }
	if (!up_) {
		up_ = true;
		wait_.Start(AnswerWait::Given::Click, now);
		return false;
	}
	if (!wait_.Over(now, GuestMs, known)) return false;
	item_ = 0;
	return true;
}

}
