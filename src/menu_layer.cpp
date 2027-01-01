#include "menu_layer.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::MenuLayer {
namespace {
using MenuOrder::Key;
using MenuOrder::Outcome;
using MenuPart::Keep;
using MenuPart::Stop;

constexpr std::string_view LostList = "in no list";

std::optional<GridJump::Direction> DirectionOf(Key key) {
	switch (key) {
	case Key::Up:    return GridJump::Direction::Up;
	case Key::Down:  return GridJump::Direction::Down;
	case Key::Left:  return GridJump::Direction::Left;
	case Key::Right: return GridJump::Direction::Right;
	default:         return std::nullopt;
	}
}
}

template <class Rule> void Menu::Forget(Rule&& ends) {
	std::erase_if(owners_, [&](const auto& owned) {
		if (!ends(owned.second)) return false;
		memory_.Forget(owned.first);
		seen_.erase(owned.first);
		return true;
	});
}

void Menu::Read(std::span<const MenuPart::Part> parts, std::vector<MenuView::Control> view, std::span<const std::string> open, const Hand& hand) {
	before_.clear();
	for (const auto& list : order_) before_.push_back(list.id);
	opens_.clear();
	rows_.clear();
	order_.clear();
	lost_.clear();
	panels_.assign(open.begin(), open.end());
	// A panel that opened or shut may cover what was asked about.
	if (question_.Pending() && panels_ != askedOver_) question_.Drop();
	values_ = false;
	recounted_ = 0;
	// The held item starts over where it lay.
	if (!hand.full) cells_.clear();
	else if (!hand_.full && at_.list) cells_[at_.list] = at_.cell;
	hand_ = hand;
	Forget([&](const Owner& owner) {
		return owner.keep == Keep::Panels && std::ranges::none_of(open, [&](const std::string& panel) { return owner.part->owns(panel); });
	});

	bool all = !view.empty(); // every panel has a part, and every part an order
	const auto ids = MenuPart::Ids(view);
	for (const auto& part : parts) opens_.push_back({.part = &part});
	for (size_t i = 0; i < view.size(); ++i) {
		const auto owner = std::ranges::find_if(parts, [&](const auto& part) { return part.owns(view[i].panel); });
		if (owner == parts.end()) { all = false; break; }
		auto& own = opens_[static_cast<size_t>(owner - parts.begin())];
		own.controls.push_back(view[i]);
		own.view.push_back(static_cast<int>(i));
		values_ = values_ || view[i].value;
	}
	std::erase_if(opens_, [](const Open& part) { return part.controls.empty(); });
	parts_ = parts;
	view_ = std::move(view);

	std::vector<bool> placed(view_.size(), false);
	for (size_t i = 0; all && i < opens_.size(); ++i) {
		auto& own = opens_[i];
		auto layout = own.part->read(own.controls, hand_);
		if (layout.lists.empty() && layout.leftOut.empty()) { all = false; break; }
		own.first = rows_.size();
		own.enter = layout.enter;
		values_ = values_ || layout.values;
		own.chooses = layout.chooses;
		const auto place = [&](int control) { if (control >= 0) placed[static_cast<size_t>(own.view[static_cast<size_t>(control)])] = true; };
		for (const int control : layout.leftOut) place(control);
		for (auto& list : layout.lists) {
			place(list.grid);
			place(list.tab);
			for (const auto& stop : list.stops) place(stop.control);
			owners_[list.id] = {own.part, layout.keep};
			rows_.push_back({i, std::move(list)});
		}
	}
	if (!all) { opens_.clear(); rows_.clear(); turning_ = 0; holds_ = false; return; }

	for (size_t i = 0; i < placed.size(); ++i)
		if (!placed[i]) lost_.push_back(i);
	if (!lost_.empty()) {
		Open rest{.first = rows_.size()};
		MenuPart::List list{.id = MenuPart::IdOf(LostList)};
		for (const size_t i : MenuPart::Reading(view_, lost_)) {
			list.stops.push_back({.id = ids[i], .control = static_cast<int>(rest.controls.size())});
			rest.controls.push_back(view_[i]);
			rest.view.push_back(static_cast<int>(i));
		}
		opens_.push_back(std::move(rest));
		rows_.push_back({opens_.size() - 1, std::move(list)});
	}
	for (const auto& row : rows_) {
		MenuOrder::List list{.id = row.list.id, .opens = row.list.opens, .shown = row.list.shown};
		for (const auto& stop : row.list.stops) list.stops.push_back(stop.id);
		order_.push_back(std::move(list));
		Watch(row.list);
	}
	if (!RowOf(turning_)) turning_ = 0;
	holds_ = std::ranges::any_of(order_, [](const auto& list) { return !list.stops.empty(); });
}

// A row the game chose by itself, after one was deleted, is where its list is come back to.
void Menu::Watch(const MenuPart::List& list) {
	const auto chosen = std::ranges::find(list.stops, list.chosen, &Stop::id);
	if (chosen == list.stops.end()) {
		if (!list.stops.empty()) seen_[list.id].count = list.stops.size();
		return;
	}
	auto& seen = seen_[list.id];
	if (seen.count && seen.count != list.stops.size()) recounted_ = list.id;
	if (seen.chosen != list.chosen && (at_.list != list.id || recounted_ == list.id))
		memory_.Keep(list.id, list.chosen, static_cast<size_t>(chosen - list.stops.begin()));
	seen = {list.chosen, list.stops.size()};
}

std::optional<size_t> Menu::RowOf(Id list) const {
	const auto found = std::ranges::find(order_, list, &MenuOrder::List::id);
	if (!list || found == order_.end()) return std::nullopt;
	return static_cast<size_t>(found - order_.begin());
}

int Menu::ControlOf(const MenuPart::List& list, const Stop& stop) const {
	const auto row = RowOf(list.id);
	return row && stop.control >= 0 ? opens_[rows_[*row].open].view[static_cast<size_t>(stop.control)] : -1;
}

std::vector<const MenuPart::List*> Menu::Lists() const {
	std::vector<const MenuPart::List*> lists;
	for (const auto& row : rows_) lists.push_back(&row.list);
	return lists;
}

Spot Menu::SpotOf(const Row& row, const Stop& stop) const {
	if (stop.control < 0) return {};
	return {opens_[row.open].view[static_cast<size_t>(stop.control)], stop.cell};
}

Spot Menu::SpotOf(const Row& row, Id stop) const {
	const auto found = std::ranges::find(row.list.stops, stop, &Stop::id);
	return found == row.list.stops.end() ? Spot{} : SpotOf(row, *found);
}

std::optional<Menu::Found> Menu::Find(Spot at) const {
	for (size_t i = 0; at && i < rows_.size(); ++i)
		for (size_t j = 0; j < rows_[i].list.stops.size(); ++j) {
			const auto& stop = rows_[i].list.stops[j];
			if (stop.control < 0 || opens_[rows_[i].open].view[static_cast<size_t>(stop.control)] != at.control) continue;
			const bool cells = opens_[rows_[i].open].controls[static_cast<size_t>(stop.control)].grid.width > 0;
			if (!cells || stop.cell == at.cell) return Found{i, j};
		}
	return std::nullopt;
}

std::optional<size_t> Menu::GridAt(Spot at) const {
	for (size_t i = 0; at && i < rows_.size(); ++i)
		if (ByCell(rows_[i]) && opens_[rows_[i].open].view[static_cast<size_t>(rows_[i].list.grid)] == at.control) return i;
	return std::nullopt;
}

Move Menu::Enter(size_t at) {
	const auto& row = rows_[at];
	if (!row.list.shown) {
		if (row.list.tab < 0) return {};
		turning_ = row.list.id;
		return {Outcome::Turn, {opens_[row.open].view[static_cast<size_t>(row.list.tab)], row.list.tabCell}};
	}
	if (ByCell(row)) {
		const auto left = cells_.find(row.list.id);
		const auto cell = left != cells_.end() ? left->second : MenuCells::FirstFree(GridOf(row), hand_).value_or(GridJump::Cell{});
		return {Outcome::Moved, {opens_[row.open].view[static_cast<size_t>(row.list.grid)], MenuCells::Fit(GridOf(row), hand_, cell)}};
	}
	const Spot to = SpotOf(row, memory_.Recall(order_[at]));
	return {to ? Outcome::Moved : Outcome::Silent, to};
}

Move Menu::Entrance(Spot games) {
	if (!holds_) return {};
	// Once a tab did not open, no tab is tried again unasked.
	const auto good = [&](size_t row) { return Counts(row) && (order_[row].shown || !refused_); };
	// A part may know better, as its panel is opened, than what was left there.
	for (size_t panel = panels_.size(); panel-- > 0;) {
		const auto open = std::ranges::find_if(opens_, [&](const Open& own) { return own.part && own.part->owns(panels_[panel]); });
		if (open == opens_.end()) continue;
		if (const size_t row = open->first + open->enter; open->chooses && row < rows_.size() && good(row) && rows_[row].list.opens) {
			memory_.Keep(rows_[row].list.id, rows_[row].list.opens, 0);
			return Enter(row);
		}
		break;
	}
	if (const auto last = memory_.Last(order_); last && good(*last)) return Enter(*last);
	if (const auto focus = Find(games); focus && rows_[focus->row].list.gamesFocus) return {Outcome::Moved, games};
	// The part whose panel was opened last, on the list it opens on or its first that has something.
	for (size_t panel = panels_.size(); panel-- > 0;)
		for (size_t open = 0; open < opens_.size(); ++open) {
			const auto& own = opens_[open];
			if (!own.part || !own.part->owns(panels_[panel])) continue;
			const auto its = [&](size_t row) { return row < rows_.size() && rows_[row].open == open && good(row); };
			if (its(own.first + own.enter)) return Enter(own.first + own.enter);
			for (size_t row = own.first; row < rows_.size(); ++row)
				if (its(row) && order_[row].shown) return Enter(row);
		}
	for (size_t row = 0; row < rows_.size(); ++row)
		if (good(row)) return Enter(row);
	return {};
}

std::optional<size_t> Menu::Beside() const {
	const auto good = [&](size_t row) { return rows_[row].list.shown && !rows_[row].list.stops.empty(); };
	// Another tab was opened: the list that is behind it.
	if (const auto own = RowOf(at_.list); own && !rows_[*own].list.shown)
		for (size_t row = 0; row < rows_.size(); ++row)
			if (rows_[row].open == rows_[*own].open && rows_[row].list.tab >= 0 && good(row)) return row;
	// Another page of its part has come: the list that page opens on.
	for (const auto& own : opens_)
		if (const size_t row = own.first + own.enter; own.part && own.part->owns(at_.panel) && row < rows_.size() && good(row)
			&& std::ranges::find(before_, rows_[row].list.id) == before_.end()) return row;
	const size_t from = std::min(at_.row, rows_.size() - 1);
	for (size_t row = from; row < rows_.size(); ++row) if (good(row)) return row;
	for (size_t row = from; row-- > 0;) if (good(row)) return row;
	return std::nullopt;
}

// The same stop, else the one now in its place, always inside the list the cursor is in: an item sent to the stash
// keeps its id, and must not take the cursor along.
Settled Menu::Kept() {
	if (const auto row = RowOf(turning_); row && rows_[*row].list.shown) {
		turning_ = 0;
		return {Enter(*row).to};
	}
	if (!at_.list) return {};
	const auto own = RowOf(at_.list);
	if (own && rows_[*own].list.shown) {
		const auto& row = rows_[*own];
		at_.row = *own;
		if (ByCell(row)) {
			const Spot to = Enter(*own).to;
			return {to, !at_.stop && to.cell == at_.cell};
		}
		const auto& stops = row.list.stops;
		if (const auto stop = std::ranges::find(stops, at_.stop, &Stop::id); at_.stop && stop != stops.end()) {
			at_.at = static_cast<size_t>(stop - stops.begin());
			return {SpotOf(row, *stop), true};
		}
		// The hand is empty again: the item over the cell is the one laid down.
		if (!at_.stop && row.list.grid >= 0)
			if (const int item = GridJump::ItemAt(GridOf(row), at_.cell); item != GridJump::Empty) {
				const auto& found = GridOf(row).items[static_cast<size_t>(item)];
				const auto stop = std::ranges::find_if(stops, [&](const Stop& other) {
					return other.control == row.list.grid && other.cell == GridJump::Cell{found.x, found.y}; });
				if (stop != stops.end()) return {SpotOf(row, *stop)};
			}
		if (!stops.empty()) return {SpotOf(row, stops[std::min(at_.at, stops.size() - 1)])};
	}
	// Its list is gone, or another tab is open: it is left where the cursor was, unless its memory has ended.
	if (at_.stop && owners_.contains(at_.list)) memory_.Keep(at_.list, at_.stop, at_.at);
	const bool stands = std::ranges::any_of(opens_, [&](const Open& open) {
		return std::ranges::any_of(open.controls, [&](const auto& control) { return control.panel == at_.panel; }); });
	const auto beside = stands ? Beside() : std::nullopt;
	return beside ? Settled{Enter(*beside).to} : Settled{};
}

Settled Menu::Settle(Spot back, Spot now, bool stays) {
	if (!holds_) return {};
	Settled settled;
	if (Find(back) || GridAt(back)) settled = {back, true};
	else if (stays || turning_) settled = at_.list || turning_ ? Kept() : Find(now) || GridAt(now) ? Settled{now, true} : Settled{};
	// Rows came or went where the cursor is: it goes to the one the game chose.
	if (const auto found = Find(settled.to); recounted_ && found && rows_[found->row].list.id == recounted_)
		if (const Spot chosen = SpotOf(rows_[found->row], rows_[found->row].list.chosen); chosen && chosen != settled.to) return {chosen};
	return settled;
}

std::string Menu::Stand(Spot at) {
	size_t row = 0;
	if (const auto grid = GridAt(at)) {
		row = *grid;
		at_ = {.list = rows_[row].list.id, .row = row, .at = at_.list == rows_[row].list.id ? at_.at : 0, .cell = at.cell};
		cells_[at_.list] = at.cell;
	} else if (const auto found = Find(at)) {
		row = found->row;
		if (!question_.Stands(rows_[row].list.stops[found->stop].id)) question_.Drop();
		at_ = {.list = rows_[row].list.id, .stop = rows_[row].list.stops[found->stop].id, .row = row, .at = found->stop, .cell = at.cell};
	} else {
		Leave();
		return {};
	}
	const auto& own = opens_[rows_[row].open];
	at_.panel = own.controls[static_cast<size_t>(std::ranges::find(own.view, at.control) - own.view.begin())].panel;
	const auto& list = rows_[row].list;
	const Id section = list.section ? list.section : list.id;
	const Id before = std::exchange(heading_, section);
	if (before == section) return {};
	size_t lists = 0;
	for (size_t i = 0; i < rows_.size(); ++i) lists += Counts(i) ? 1 : 0;
	return lists < 2 ? std::string{} : !before && !list.opening.empty() ? list.opening : list.name;
}

Move Menu::Press(Spot at, Key key, bool held, bool wrap) {
	if (!holds_) return {};
	turning_ = 0;
	refused_ = false;
	question_.Drop();
	const Move stays{held ? Outcome::Silent : Outcome::Stays, at};
	const auto direction = DirectionOf(key);
	const auto grid = GridAt(at);
	if (grid && (direction || key == Key::First || key == Key::Last)) {
		const auto& cells = GridOf(rows_[*grid]);
		const auto cell = direction ? MenuCells::Step(cells, hand_, at.cell, *direction, wrap && !held)
			: MenuCells::Fit(cells, hand_, key == Key::First ? GridJump::Cell{} : GridJump::Cell{cells.width, cells.height});
		return cell == at.cell ? stays : Move{Outcome::Moved, {at.control, cell}};
	}
	const auto found = Find(at);
	if (!grid && !found) return Entrance({});
	// With an item in hand Left and Right are the cells', and change no list from a slot either.
	if (hand_.full && (key == Key::Left || key == Key::Right)) return stays;
	const size_t row = grid ? *grid : found->row;
	const Id stop = grid ? memory_.Recall(order_[row]) : order_[row].stops[found->stop];
	if (!stop) return stays;
	const auto move = MenuOrder::Press(order_, stop, key, {.wrap = wrap, .held = held, .values = values_}, memory_);
	if (move.outcome == Outcome::Turn)
		if (const auto to = RowOf(move.list)) return Enter(*to);
	if (move.outcome != Outcome::Moved) return {move.outcome, at};
	const size_t to = MenuOrder::Find(order_, move.to)->list;
	if (grid && to == *grid) return stays;
	return ByCell(rows_[to]) ? Enter(to) : Move{Outcome::Moved, SpotOf(rows_[to], move.to)};
}

Usable Menu::Next(Spot at, bool back) {
	using Kind = Usable::Kind;
	question_.Drop();
	if (!holds_) return {};
	const auto grid = GridAt(at);
	if (hand_.full) {
		// A size the tables do not know has no free places to tell.
		if (!grid || hand_.width < 1 || hand_.height < 1) return {};
		const auto cell = MenuCells::NextFree(GridOf(rows_[*grid]), hand_, at.cell, back);
		if (!cell) return {Kind::NoRoom};
		return {*cell == at.cell ? Kind::Stays : Kind::Moved, {at.control, *cell}};
	}
	const auto found = Find(at);
	if (!found) return {};
	const auto& row = rows_[found->row];
	const auto& own = opens_[row.open];
	if (own.part && own.part->takes) {
		// The part's stops in the row of its lists, round from the cursor's.
		std::vector<Found> stops;
		size_t here = 0;
		for (size_t i = 0; i < rows_.size(); ++i) {
			if (rows_[i].open != row.open) continue;
			for (size_t j = 0; j < rows_[i].list.stops.size(); ++j) {
				if (i == found->row && j == found->stop) here = stops.size();
				stops.push_back({i, j});
			}
		}
		for (size_t step = 1; step <= stops.size(); ++step) {
			const auto& next = stops[(here + (back ? stops.size() - step : step)) % stops.size()];
			const auto& list = rows_[next.row].list;
			const auto& stop = list.stops[next.stop];
			if (!own.part->takes({own.controls, list, stop})) continue;
			if (next.row == found->row && next.stop == found->stop) return {Kind::Stays, at};
			if (list.shown) return {Kind::Moved, SpotOf(rows_[next.row], stop)};
			if (list.tab < 0) continue;
			memory_.Keep(list.id, stop.id, next.stop);
			return {Kind::Turn, Enter(next.row).to};
		}
	}
	std::string words = own.part && own.part->room ? own.part->room(own.controls, row.list) : std::string{};
	if (words.empty()) return {};
	return {Kind::Say, at, std::move(words)};
}

std::optional<Move> Menu::TurnTab(Spot at, int delta) {
	const auto found = holds_ ? Find(at) : std::nullopt;
	if (!found || rows_[found->row].list.tab < 0) return std::nullopt;
	question_.Drop();
	turning_ = 0;
	refused_ = false;
	const size_t open = rows_[found->row].open;
	for (size_t row = found->row;;) {
		if (delta > 0 ? row + 1 >= rows_.size() : row == 0) return Move{Outcome::Stays, at};
		row = delta > 0 ? row + 1 : row - 1;
		if (rows_[row].open == open && rows_[row].list.tab >= 0) return Enter(row);
	}
}

std::optional<Menu::Own> Menu::Resolve(Spot at) const {
	if (at.control < 0 || static_cast<size_t>(at.control) >= view_.size()) return std::nullopt;
	const auto& panel = view_[static_cast<size_t>(at.control)].panel;
	const auto part = std::ranges::find_if(parts_, [&](const auto& one) { return one.owns(panel); });
	if (part == parts_.end() || (!part->check && !part->enterAtOnce)) return std::nullopt;
	Own own{.part = &*part};
	int local = -1;
	for (size_t i = 0; i < view_.size(); ++i) {
		if (!part->owns(view_[i].panel)) continue;
		if (static_cast<int>(i) == at.control) local = static_cast<int>(own.controls.size());
		own.controls.push_back(view_[i]);
	}
	for (auto& list : part->read(own.controls, hand_).lists)
		for (const auto& stop : list.stops)
			if (stop.control == local) {
				own.stop = stop;
				own.list = std::move(list);
				return own;
			}
	return std::nullopt;
}

bool Menu::AtOnce(Spot at) const {
	const auto own = Resolve(at);
	return own && own->part->enterAtOnce;
}

Acted Menu::Act(Spot at, const MenuPart::Press& press) {
	using Kind = Acted::Kind;
	if (const auto own = Resolve(at); own && own->part->check) {
		const auto check = own->part->check(own->At(), press);
		if (check.kind == MenuPart::Check::Kind::Refuse) {
			question_.Drop();
			return {Kind::Say, check.words};
		}
		if (check.kind == MenuPart::Check::Kind::Ask) {
			const auto asked = Asked(own->stop.id, check, press.with, press.now, check.more && own->part->more, panels_);
			if (asked.kind != Kind::Click) return asked;
		}
	}
	question_.Drop();
	const auto grid = GridAt(at);
	// The game lays an item over one other at most, and says nothing of a press over more.
	if (grid && press.button == MenuPart::Button::Left && MenuCells::Under(GridOf(rows_[*grid]), hand_, at.cell).size() > 1)
		return {Kind::NoRoom};
	const auto found = grid ? std::nullopt : Find(at);
	if (!found) return {};
	const auto& row = rows_[found->row];
	const auto& own = opens_[row.open];
	const bool done = own.part && own.part->press && own.part->press({own.controls, row.list, row.list.stops[found->stop]}, press);
	return {done ? Kind::Done : Kind::Click};
}

Acted Menu::Asked(Id stop, const MenuPart::Check& check, ClickModifiers::Keys with, uint64_t now, bool more,
	std::span<const std::string> open) {
	using Kind = Acted::Kind;
	switch (question_.Answer(stop, check.state, with, now)) {
	case MenuAsk::Question::Heard::TooSoon: return {Kind::Done};
	case MenuAsk::Question::Heard::Unasked:
		question_.Ask(stop, check.state, with, more, now);
		askedOver_.assign(open.begin(), open.end());
		return {Kind::Say, check.words};
	case MenuAsk::Question::Heard::Confirmed: break;
	}
	return {Kind::Click};
}

bool Menu::Answerable(Id stop, uint64_t state, ClickModifiers::Keys with, uint64_t now) const {
	auto question = question_; // answered on a copy: asking changes nothing
	return question.Answer(stop, state, with, now) == MenuAsk::Question::Heard::Confirmed;
}

void Menu::Over(std::span<const std::string> open) {
	if (question_.Pending() && !std::ranges::equal(open, askedOver_)) question_.Drop();
}

std::string Menu::Follow(Spot at, uint64_t now) {
	if (!question_.More()) return {};
	const auto own = Resolve(at);
	if (!own || !own->part->more || !question_.Stands(own->stop.id)) return {};
	auto words = own->part->more(own->At(), now);
	if (!words.empty()) question_.Told();
	return words;
}

std::string Menu::Line(Spot at) const {
	if (const auto grid = GridAt(at)) {
		const auto& row = rows_[*grid];
		const auto& own = opens_[row.open];
		return own.part && own.part->cell ? own.part->cell(own.controls, row.list, at.cell, hand_) : std::string{};
	}
	const auto found = Find(at);
	if (!found) return {};
	const auto& row = rows_[found->row];
	const auto& own = opens_[row.open];
	return own.part && own.part->line ? own.part->line({own.controls, row.list, row.list.stops[found->stop]}) : std::string{};
}

bool Menu::Step(Spot at, bool up, const MenuPart::Press& press) const {
	const auto found = GridAt(at) ? std::nullopt : Find(at);
	if (!found) return false;
	const auto& row = rows_[found->row];
	const auto& own = opens_[row.open];
	return own.part && own.part->step && own.part->step({own.controls, row.list, row.list.stops[found->stop]}, up, press);
}

std::string Menu::Where(Spot at) const {
	const auto grid = GridAt(at);
	const auto found = grid ? std::nullopt : Find(at);
	if (!grid && !found) return {};
	const auto& row = rows_[grid ? *grid : found->row];
	const auto& own = opens_[row.open];
	std::string words;
	const auto add = [&](const std::string& more) { if (!more.empty()) words += (words.empty() ? "" : ", ") + more; };
	if (found) add(std::to_string(found->stop + 1) + "/" + std::to_string(row.list.stops.size()));
	if (rows_.size() > 1) add(row.list.name);
	if (found && own.part && own.part->where) add(own.part->where({own.controls, row.list, row.list.stops[found->stop]}));
	return words;
}

void Menu::Release() {
	Forget([](const Owner& owner) { return owner.keep != Keep::Game; });
	memory_.Forget(MenuPart::IdOf(LostList));
	opens_.clear();
	rows_.clear();
	order_.clear();
	lost_.clear();
	before_.clear();
	cells_.clear();
	holds_ = false;
	recounted_ = turning_ = 0;
	refused_ = false;
	view_.clear();
	question_.Drop();
	Leave();
}

void Menu::NewGame() {
	question_.Drop();
	Forget([](const Owner& owner) { return owner.keep == Keep::Game; });
}
}
