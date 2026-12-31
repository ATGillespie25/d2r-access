#include "inventory_moves.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::InventoryMoves {
namespace {
const Item* Find(const std::vector<Item>& items, uint32_t id) {
	const auto found = std::ranges::find(items, id, &Item::id);
	return found == items.end() ? nullptr : &*found;
}
bool Moved(const Item& now, const Item& before) { return now.place != before.place || now.x != before.x || now.y != before.y; }
}

void Watch::Asked(const Item& item, uint64_t now, Ask ask, Kind kind) {
	Forget(item.id);
	waiting_.push_back({.item = item, .asked = ask, .kind = kind, .since = now});
}

bool Watch::Asks() const { return std::ranges::any_of(waiting_, [](const Waiting& waiting) { return waiting.asked != Ask::Nothing && !waiting.refused; }); }

bool Watch::Busy() const { return std::ranges::any_of(waiting_, [](const Waiting& waiting) { return !waiting.refused || waiting.gone; }); }

Ask Watch::AskedOf(uint32_t id) const {
	const auto found = std::ranges::find(waiting_, id, [](const Waiting& waiting) { return waiting.item.id; });
	return found == waiting_.end() ? Ask::Nothing : found->asked;
}

bool Watch::Look(const Seen& seen, bool down, const AnswerClock& now) {
	bool answered = false;
	for (auto& waiting : waiting_) {
		if (waiting.asked == Ask::Nothing || waiting.refused) continue;
		const auto& item = waiting.item;
		const auto* there = Find(*seen.items, item.id);
		if (item.id == seen.held || (there && Moved(*there, item))) { answered = true; continue; }
		if (!there) { // one that was to go somewhere may be on its way there
			answered |= waiting.asked == Ask::Use || (seen.grounded && seen.grounded(item.id));
			continue;
		}
		if (down) { waiting.up = false; continue; }
		if (!waiting.up) {
			waiting.up = true;
			waiting.wait.Start(AnswerWait::Given::Click, now);
			continue;
		}
		// Of one that may work and stay the game's turn would tell nothing, and of a sale, a drop or a move nobody has yet
		// measured that it does, as tests can't hold Ctrl or Shift. Both are given their time on a host too.
		const auto clock = waiting.kind == Kind::Stays || waiting.asked == Ask::Move ? AnswerClock{.ms = now.ms} : now;
		if (!waiting.over) waiting.over = waiting.wait.Over(clock, GuestMs, waiting.kind == Kind::Useless);
		answered |= waiting.over;
	}
	return answered;
}

void Watch::Forget(uint32_t id) {
	std::erase_if(waiting_, [id](const Waiting& waiting) { return waiting.item.id == id; });
}

void Watch::Compare(const Seen& seen, uint64_t now) {
	if (seen.gold >= 0) {
		const int before = std::exchange(gold_, seen.gold);
		if (rise_ && now - roseAt_ > PaidMs) rise_ = 0;
		if (before >= 0 && seen.gold > before && seen.shop) { rise_ += seen.gold - before; roseAt_ = now; }
		else if (before > seen.gold || !seen.shop) rise_ = 0;
	}
	if (seen.before)
		for (const auto& item : *seen.before)
			if (item.id != seen.held && !Find(*seen.items, item.id)
				&& std::ranges::none_of(waiting_, [&](const Waiting& waiting) { return waiting.item.id == item.id; }))
				waiting_.push_back({.item = item, .since = now});
	for (auto& waiting : waiting_) {
		const bool gone = waiting.item.id != seen.held && !Find(*seen.items, waiting.item.id);
		if (gone && !waiting.gone) waiting.since = now;
		waiting.gone = gone;
	}
}

std::vector<Result> Watch::Tick(const Seen& seen, uint64_t now) {
	Compare(seen, now);
	std::vector<Result> results;
	std::vector<Waiting> sold;
	std::erase_if(waiting_, [&](const Waiting& waiting) {
		const auto& item = waiting.item;
		const auto done = [&](Outcome outcome) { results.push_back({item, outcome, waiting.asked}); return true; };
		if (!waiting.gone) {
			const auto* there = Find(*seen.items, item.id);
			if (!there || Moved(*there, item) || waiting.asked == Ask::Nothing) return done(Outcome::Quiet);
			if (!waiting.over || waiting.refused) return false;
			(void)done(Outcome::Refused);
			// What a transmute uses up leaves the cube too, and that is no late answer.
			return waiting.kind != Kind::Plain || item.place == InventoryArrivals::Place::Cube;
		}
		if (seen.grounded && seen.grounded(item.id)) return done(Outcome::Dropped);
		if (seen.carried && seen.carried(item.id)) return done(Outcome::Quiet);
		// Refused before, it may just as well be sold by now.
		if (waiting.asked == Ask::Use && !(waiting.refused && seen.shop)) return done(Outcome::Used);
		if (seen.shop && rise_ > 0) { sold.push_back(waiting); return true; }
		return now - waiting.since >= GoneMs && done(Outcome::Gone);
	});
	for (auto& waiting : waiting_) waiting.refused |= waiting.over && !waiting.gone;
	// Two sold in one look share a sum that can't be told apart.
	for (const auto& waiting : sold) results.push_back({waiting.item, Outcome::Sold, waiting.asked, sold.size() == 1 ? rise_ : 0});
	if (!sold.empty()) rise_ = 0;
	return results;
}
}
