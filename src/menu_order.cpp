#include "menu_order.h"

#include <algorithm>

namespace D2RAccess::MenuOrder {
namespace {
bool Has(const List& list, Id stop) { return std::ranges::find(list.stops, stop) != list.stops.end(); }
// Whether Tab stops there.
bool Counts(const List& list) { return !list.stops.empty() || !list.shown; }
}

Step Next(size_t at, size_t count, int delta, bool wrap) {
	if (!count || !delta) return {at, false};
	const bool past = delta > 0 ? at + 1 >= count : at == 0;
	if (past && !wrap) return {at, true};
	return {delta > 0 ? (at + 1) % count : (at + count - 1) % count, past};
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
	if (const auto at = Find(lists, stop)) left_[lists[at->list].id] = {stop, at->stop, ++stood_};
}

void Memory::Keep(Id list, Id stop, size_t at) {
	auto& left = left_[list];
	left = {stop, at, left.stood};
}

Id Memory::Recall(const List& list) const {
	if (list.stops.empty()) return 0;
	if (const auto left = left_.find(list.id); left != left_.end())
		return Has(list, left->second.stop) ? left->second.stop : list.stops[std::min(left->second.at, list.stops.size() - 1)];
	return Has(list, list.opens) ? list.opens : list.stops.front();
}

std::optional<size_t> Memory::Last(std::span<const List> lists) const {
	std::optional<size_t> last;
	uint64_t latest = 0;
	for (size_t i = 0; i < lists.size(); ++i)
		if (const auto left = left_.find(lists[i].id); left != left_.end() && left->second.stood > latest && Counts(lists[i])) {
			last = i;
			latest = left->second.stood;
		}
	return last;
}

Id Memory::Entrance(std::span<const List> lists) const {
	if (const auto last = Last(lists)) return Recall(lists[*last]);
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
	const bool single = std::ranges::count_if(lists, Counts) < 2;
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
		size_t list = where->list;
		bool round = false;
		do {
			const auto step = Next(list, lists.size(), key == Key::NextList ? 1 : -1, true);
			round = round || step.past;
			list = step.at;
		} while (!Counts(lists[list]));
		// The lists are a ring whatever `wrap` says; a held key still stops at the last of them.
		if (round && rules.held) return {Outcome::Silent, at};
		if (!lists[list].shown) return {Outcome::Turn, at, lists[list].id};
		return to(memory.Recall(lists[list]));
	}
	const auto& stops = lists[where->list].stops;
	size_t next = where->stop;
	if (key == Key::First) next = 0;
	else if (key == Key::Last) next = stops.size() - 1;
	else next = Next(where->stop, stops.size(), key == Key::Down ? 1 : -1, rules.wrap && !rules.held).at;
	return next == where->stop ? here : to(stops[next]);
}
}
