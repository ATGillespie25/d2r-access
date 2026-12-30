#include "menu_order.h"

#include <algorithm>

namespace D2RAccess::MenuOrder {
namespace {
bool Has(const List& list, Id stop) { return std::ranges::find(list.stops, stop) != list.stops.end(); }
}

std::optional<Position> Find(std::span<const List> lists, Id stop) {
	for (size_t i = 0; stop && i < lists.size(); ++i) {
		const auto& stops = lists[i].stops;
		if (const auto at = std::ranges::find(stops, stop); at != stops.end())
			return Position{i, static_cast<size_t>(at - stops.begin()), stops.size()};
	}
	return std::nullopt;
}

void Memory::Stand(std::span<const List> lists, Id stop) {
	const auto at = Find(lists, stop);
	if (!at) return;
	last_ = lists[at->list].id;
	left_[last_] = {stop, at->stop};
}

Id Memory::Recall(const List& list) const {
	if (list.stops.empty()) return 0;
	if (const auto left = left_.find(list.id); left != left_.end())
		return Has(list, left->second.stop) ? left->second.stop : list.stops[std::min(left->second.at, list.stops.size() - 1)];
	return Has(list, list.opens) ? list.opens : list.stops.front();
}

Id Memory::Entrance(std::span<const List> lists) const {
	for (const auto& list : lists)
		if (list.id == last_ && !list.stops.empty()) return Recall(list);
	for (const auto& list : lists)
		if (!list.stops.empty()) return Recall(list);
	return 0;
}

Move Press(std::span<const List> lists, Id at, Key key, const Rules& rules, Memory& memory) {
	const auto where = Find(lists, at);
	if (!where) {
		const Id to = memory.Entrance(lists);
		memory.Stand(lists, to);
		return {to ? Outcome::Moved : Outcome::Silent, to};
	}
	memory.Stand(lists, at);
	const bool sideways = key == Key::Left || key == Key::Right;
	if (sideways && rules.values) return {Outcome::Value, at};
	const bool single = std::ranges::count_if(lists, [](const List& list) { return !list.stops.empty(); }) < 2;
	if (key == Key::Right) key = Key::NextList;
	if (key == Key::Left) key = Key::PreviousList;
	if (single && key == Key::NextList) key = Key::Down;
	if (single && key == Key::PreviousList) key = Key::Up;

	const Move here{rules.held ? Outcome::Silent : Outcome::Stays, at};
	const auto to = [&](Id stop) {
		memory.Stand(lists, stop);
		return Move{Outcome::Moved, stop};
	};
	if (key == Key::NextList || key == Key::PreviousList) {
		const bool next = key == Key::NextList;
		size_t list = where->list;
		bool round = false;
		do {
			round = round || (next ? list + 1 == lists.size() : list == 0);
			list = (list + (next ? 1 : lists.size() - 1)) % lists.size();
		} while (lists[list].stops.empty());
		// The lists are a ring whatever `wrap` says; a held key still stops at the last of them.
		if (round && rules.held) return {Outcome::Silent, at};
		return to(memory.Recall(lists[list]));
	}
	const auto& stops = lists[where->list].stops;
	const size_t last = stops.size() - 1;
	size_t next = where->stop;
	if (key == Key::First) next = 0;
	else if (key == Key::Last) next = last;
	else if (key == Key::Down) next = where->stop < last ? where->stop + 1 : (rules.wrap && !rules.held ? 0 : last);
	else next = where->stop > 0 ? where->stop - 1 : (rules.wrap && !rules.held ? last : 0);
	return next == where->stop ? here : to(stops[next]);
}
}
