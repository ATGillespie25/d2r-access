#include "item_hand.h"

namespace D2RAccess::ItemHand {

Outcome Resolve(uint32_t heldBefore, uint32_t heldNow, const Under& before, const Under& after, bool filler, bool dropPressed) {
	if (!heldBefore || heldNow == heldBefore) return Outcome::None;
	// The game hands back the item it was put on when the two cannot combine.
	if (heldNow) return Outcome::Swapped;
	// Confirm socketing from the verified native filled count, not merely an
	// emptied hand over a socketed item. A stale or unknown count stays quiet.
	if (!dropPressed && before.id && before.id != heldBefore && after.id == before.id) {
		if (filler && before.sockets && after.sockets == before.sockets
			&& before.filled != UnknownFilled && after.filled != UnknownFilled
			&& before.filled < before.sockets && after.filled <= after.sockets
			&& after.filled == before.filled + 1) return Outcome::Socketed;
		if (after.quantity > before.quantity) return Outcome::Merged;
	}
	return dropPressed ? Outcome::Thrown : Outcome::Placed;
}

Settling::Answer Settling::Tick(const Seen& seen, uint64_t now) {
	if (!id_) return Answer::None;
	const bool due = now >= since_ + WaitMs, lost = now >= since_ + LostMs;
	// A cell may still show the item for a moment after it left, so the focus alone is believed last.
	// A mercenary's slot is known by the focus only, as the item is no longer the player's.
	const auto answer = seen.grounded ? Answer::Dropped
		: seen.focused && (seen.carried || due) ? Answer::Placed
		: seen.paid && !seen.carried ? Answer::Sold
		: (due && seen.carried) || lost ? Answer::Released : Answer::None;
	if (answer != Answer::None) id_ = 0;
	return answer;
}

void Names::Remember(uint32_t id, const std::string& base, uint32_t quality, const std::string& name) {
	if (id && !name.empty()) names_[id] = {base, quality, name};
}

std::string Names::Recall(uint32_t id, const std::string& base, uint32_t quality) const {
	const auto found = names_.find(id);
	if (found == names_.end() || found->second.base != base || found->second.quality != quality) return {};
	return found->second.name;
}

}
