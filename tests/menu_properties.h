#pragma once

#include "menu_layer.h"
#include "test_support.h"

#include <algorithm>
#include <cstdlib>
#include <span>
#include <string>
#include <utility>
#include <vector>

// What must hold of every menu, whatever part made its lists. A test gives a World: the open menu as the game would
// show it, which answers a click on a tab. A Player presses keys in it, and does with the layer's answers what
// menu_cursor_service.cpp does.
namespace D2RAccess::MenuProperties {
using MenuLayer::Spot;
using MenuOrder::Key;
using MenuOrder::Outcome;

// A menu that no key changes.
struct Still {
	std::vector<MenuView::Control> view;
	std::vector<std::string> open;
	MenuLayer::Hand hand{};
	std::vector<MenuView::Control> View() const { return view; }
	void Click(Spot) {}
};

template <class World>
class Player {
public:
	Player(std::span<const MenuPart::Part> parts, World world, Spot games = {}) : world(std::move(world)), parts_(parts), games_(games) { Look(); }

	// The menu read again, and the cursor put where it belongs. `back`: what covered it has closed.
	void Look(Spot back = {}) {
		view_ = world.View();
		menu.Read(parts_, view_, world.open, world.hand);
		auto to = menu.Settle(back, at, static_cast<bool>(at)).to;
		if (!to && !menu.Turning()) {
			const auto entrance = menu.Entrance(games_);
			if (entrance.outcome == Outcome::Turn) return Open(entrance.to);
			to = entrance.to;
		}
		if (to) Land(to);
	}
	Outcome Press(Key key, bool wrap = true, bool held = false) {
		const auto move = menu.Press(at, key, held, wrap);
		if (move.outcome == Outcome::Moved) Land(move.to);
		if (move.outcome == Outcome::Turn) Open(move.to);
		return move.outcome;
	}
	// The list and the stop or the cell the cursor is on: the same after a rebuild, where a control's index is not.
	std::pair<MenuOrder::Id, std::string> Here() const {
		for (const auto* list : menu.Lists()) {
			if (world.hand.full && list->grid >= 0 && list->shown && menu.ControlOf(*list, {.control = list->grid}) == at.control)
				return {list->id, std::to_string(at.cell.x) + "," + std::to_string(at.cell.y)};
			for (const auto& stop : list->stops)
				if (menu.ControlOf(*list, stop) == at.control && at && stop.cell == at.cell) return {list->id, std::to_string(stop.id)};
		}
		return {};
	}
	const MenuPart::List& List() const {
		for (const auto* list : menu.Lists())
			if (list->id == Here().first) return *list;
		Check(false, "the cursor is in a list");
		std::abort();
	}
	std::string Name() const { return at ? view_[static_cast<size_t>(at.control)].name : "nowhere"; }

	MenuLayer::Menu menu;
	World world;
	Spot at;
	std::string heading; // the last a landing gave

private:
	void Land(Spot to) { at = to; heading = menu.Stand(to); }
	void Open(Spot tab) {
		world.Click(tab);
		Look();
		Check(!menu.Turning(), "a tab that opened is landed behind");
	}
	std::span<const MenuPart::Part> parts_;
	Spot games_;
	std::vector<MenuView::Control> view_;
};

// Every control is a stop once, or walked by its cells, or a list's tab, or left out by its part on purpose; and no
// two things have an id between them.
template <class World>
void NothingLost(std::span<const MenuPart::Part> parts, const Player<World>& player) {
	const auto view = player.world.View();
	Check(player.menu.Holds(), "the parts have the menu");
	std::vector<int> stops(view.size()), other(view.size());
	std::vector<MenuOrder::Id> ids;
	for (const auto* list : player.menu.Lists()) {
		ids.push_back(list->id);
		for (const int control : {list->grid, list->tab})
			if (control >= 0) ++other[static_cast<size_t>(player.menu.ControlOf(*list, {.control = control}))];
		for (const auto& stop : list->stops) {
			ids.push_back(stop.id);
			if (stop.control >= 0) ++stops[static_cast<size_t>(player.menu.ControlOf(*list, stop))];
		}
	}
	for (const auto& part : parts) {
		std::vector<MenuView::Control> own;
		std::vector<size_t> where;
		for (size_t i = 0; i < view.size(); ++i)
			if (part.owns(view[i].panel)) { own.push_back(view[i]); where.push_back(i); }
		if (!own.empty())
			for (const int control : part.read(own, player.world.hand).leftOut) ++other[where[static_cast<size_t>(control)]];
	}
	for (size_t i = 0; i < view.size(); ++i) {
		Check(stops[i] || other[i], "no control is lost: " + view[i].name);
		if (!view[i].grid.width) Check(stops[i] <= 1, "and none is two stops: " + view[i].name);
	}
	std::ranges::sort(ids);
	Check(std::ranges::adjacent_find(ids) == ids.end(), "no two stops or lists have the same id");
}

// Down visits each stop once and comes back; every key that moves is undone by its opposite, one that doesn't is
// answered, and a held one stops at the end.
template <class World>
void Walk(const Player<World>& start) {
	constexpr std::pair<Key, Key> Opposites[] = {{Key::Up, Key::Down}, {Key::Down, Key::Up}, {Key::Left, Key::Right},
		{Key::Right, Key::Left}, {Key::NextList, Key::PreviousList}, {Key::PreviousList, Key::NextList}};
	auto player = start;
	(void)player.Press(Key::First);
	const auto first = player.Here();
	const auto stops = player.List().stops;
	std::vector<std::string> walked;
	for (size_t i = 0; i < stops.size(); ++i) {
		const auto from = player.Here();
		Check(from == std::pair{first.first, std::to_string(stops[i].id)}, "Down walks the list in its order");
		walked.push_back(from.second);
		for (const bool wrap : {true, false})
			for (const auto& [key, back] : Opposites) {
				auto there = player;
				const auto outcome = there.Press(key, wrap);
				if (outcome != Outcome::Moved && outcome != Outcome::Turn) {
					Check(there.Here() == from && (outcome == Outcome::Stays || outcome == Outcome::Value), "a key that does not move is answered");
					continue;
				}
				Check(there.Here() != from, "a move goes somewhere else");
				if (key == Key::Up || key == Key::Down) Check(there.Here().first == from.first, "Up and Down stay in the list");
				(void)there.Press(back, wrap);
				Check(there.Here() == from, "and the opposite key goes back");
			}
		(void)player.Press(Key::Down);
	}
	Check(player.Here() == first, "and round to the first");
	std::ranges::sort(walked);
	Check(std::ranges::adjacent_find(walked) == walked.end(), "each stop once");
	(void)player.Press(Key::Last);
	const auto last = player.Here();
	Check(last.second == std::to_string(stops.back().id), "End is the last");
	Check(player.Press(Key::Down, true, true) == Outcome::Silent && player.Here() == last, "a held Down stops there and says nothing");
	Check(player.Press(Key::Down, false) == Outcome::Stays && player.Here() == last, "without wrapping it stays and is read again");
}

// A grid with an item in hand: every cell the arrows reach is left again by the opposite one.
template <class World>
void Cells(const Player<World>& start) {
	constexpr std::pair<Key, Key> Opposites[] = {{Key::Up, Key::Down}, {Key::Down, Key::Up}, {Key::Left, Key::Right}, {Key::Right, Key::Left}};
	std::vector<Player<World>> open{start};
	std::vector<std::pair<MenuOrder::Id, std::string>> seen{start.Here()};
	while (!open.empty()) {
		const auto player = open.back();
		open.pop_back();
		for (const bool wrap : {true, false})
			for (const auto& [key, back] : Opposites) {
				auto there = player;
				if (there.Press(key, wrap) != Outcome::Moved) {
					Check(there.Here() == player.Here(), "a key that does not move is answered");
					continue;
				}
				Check(there.Here().first == start.Here().first && there.Here() != player.Here(), "the arrows stay in the grid");
				if (std::ranges::find(seen, there.Here()) == seen.end()) { seen.push_back(there.Here()); open.push_back(there); }
				(void)there.Press(back, wrap);
				Check(there.Here() == player.Here(), "and the opposite key goes back");
			}
	}
}

// Both of the above in every list of the menu, from where it is entered.
template <class World>
Player<World> All(std::span<const MenuPart::Part> parts, World world, Spot games = {}) {
	const Player<World> start(parts, std::move(world), games);
	Check(static_cast<bool>(start.at), "the menu is entered somewhere");
	auto player = start;
	std::vector<MenuOrder::Id> lists;
	size_t count = 0;
	for (const auto* list : start.menu.Lists()) count += !list->stops.empty() || !list->shown ? 1 : 0;
	for (size_t i = 0; i < count; ++i) {
		NothingLost(parts, player);
		if (player.world.hand.full && player.List().grid >= 0) Cells(player);
		else Walk(player);
		lists.push_back(player.List().id);
		if (count > 1) (void)player.Press(Key::NextList);
	}
	Check(player.Here() == start.Here(), "Tab goes round the lists");
	std::ranges::sort(lists);
	Check(std::ranges::adjacent_find(lists) == lists.end(), "each once");
	return start;
}
}
