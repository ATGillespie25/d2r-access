#include "inventory_moves.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::InventoryMoves {
namespace {
const Item* Find(const std::vector<Item>& items, uint32_t id) {
	const auto found = std::ranges::find(items, id, &Item::id);
	return found == items.end() ? nullptr : &*found;
}
}

void Watch::Asked(const Item& item, uint64_t now, Ask ask) {
	Forget(item.id);
	waiting_.push_back({item, ask, now});
}

bool Watch::Asks() const { return std::ranges::any_of(waiting_, [](const Waiting& waiting) { return waiting.asked != Ask::Nothing; }); }

void Watch::Held(uint64_t now) {
	for (auto& waiting : waiting_) if (waiting.asked != Ask::Nothing && !waiting.gone) waiting.since = now;
}

bool Watch::Asks(uint32_t id) const {
	return std::ranges::any_of(waiting_, [id](const Waiting& waiting) { return waiting.asked != Ask::Nothing && waiting.item.id == id; });
}

void Watch::Forget(uint32_t id) {
	std::erase_if(waiting_, [id](const Waiting& waiting) { return waiting.item.id == id; });
}

void Watch::Look(const Seen& seen, uint64_t now) {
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
				waiting_.push_back({item, Ask::Nothing, now});
	for (auto& waiting : waiting_) {
		const bool gone = waiting.item.id != seen.held && !Find(*seen.items, waiting.item.id);
		if (gone && !waiting.gone) waiting.since = now;
		waiting.gone = gone;
	}
}

std::vector<Result> Watch::Tick(const Seen& seen, uint64_t now) {
	Look(seen, now);
	std::vector<Result> results;
	std::vector<Waiting> sold;
	std::erase_if(waiting_, [&](const Waiting& waiting) {
		const auto& item = waiting.item;
		const auto done = [&](Outcome outcome) { results.push_back({item, outcome, waiting.asked}); return true; };
		if (!waiting.gone) {
			const auto* there = Find(*seen.items, item.id);
			if (!there || there->place != item.place || there->x != item.x || there->y != item.y || waiting.asked == Ask::Nothing) return done(Outcome::Quiet);
			return now - waiting.since >= RefusedMs && done(Outcome::Refused);
		}
		if (seen.grounded && seen.grounded(item.id)) return done(Outcome::Dropped);
		if (seen.carried && seen.carried(item.id)) return done(Outcome::Quiet);
		if (waiting.asked == Ask::Use) return done(Outcome::Used);
		if (seen.shop && rise_ > 0) { sold.push_back(waiting); return true; }
		return now - waiting.since >= GoneMs && done(Outcome::Gone);
	});
	// Two sold in one look share a sum that can't be told apart.
	for (const auto& waiting : sold) results.push_back({waiting.item, Outcome::Sold, waiting.asked, sold.size() == 1 ? rise_ : 0});
	if (!sold.empty()) rise_ = 0;
	return results;
}
}
