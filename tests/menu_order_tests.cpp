#include "front_menu_order.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;
using FrontMenuOrder::Control;
using MenuOrder::Id;
using MenuOrder::Key;
using MenuOrder::Memory;
using MenuOrder::Outcome;
using MenuOrder::Rules;

namespace {
constexpr std::string_view Panel = "MainMenuPanel", Ribbon = "MainMenuButtonRibbon", Select = "CharacterSelectPanel",
	Links = "MainMenuLinks";

Control Make(std::string_view panel, std::string name, MenuCursor::Rect rect) {
	return {std::string(panel), std::move(name), rect};
}
Control Row(int index, bool chosen = false) {
	Control row = Make(Select, "ListItem" + std::to_string(index), {1559, 36 + 92 * index, 306, 92});
	row.character = true;
	row.chosen = chosen;
	return row;
}

// The main menu as the owner's log of 2026-12-30 had it at 12:26:22, with the link tile of 12:26:23.
std::vector<Control> MainMenu(int characters = 3, bool link = false, int chosen = 0) {
	std::vector<Control> menu{
		Make(Panel, "QuickPlayButton", {605, 933, 304, 72}), Make(Panel, "D2RLoaderSettingsButton", {734, 1009, 46, 44}),
		Make(Panel, "TCP", {1010, 933, 304, 72}), Make(Panel, "D2RLoaderNotificationButton", {1440, 33, 64, 64}),
		Make(Ribbon, "Settings", {83, 410, 235, 59}), Make(Ribbon, "Cinematics", {83, 480, 235, 59}),
		Make(Ribbon, "Credits", {83, 550, 235, 59}), Make(Ribbon, "Exit", {83, 620, 235, 59}),
		Make(Select, "CreateCharacter", {1602, 908, 235, 59}), Make(Select, "DeleteCharacter", {1640, 990, 46, 44}),
		Make(Select, "ConvertCharacter", {1752, 990, 46, 44}),
	};
	for (int i = 0; i < characters; ++i) menu.push_back(Row(i, i == chosen));
	if (link) menu.push_back(Make(Links, "D2RLoaderUpdateButton", {429, 161, 235, 59}));
	return menu;
}
std::vector<Control> Dialog(std::string_view panel) {
	return {Make(panel, "Dismiss", {959, 556, 265, 51}), Make(panel, "Confirm", {686, 558, 265, 51})};
}
std::vector<Control> Difficulty(bool nightmare, bool hell) {
	constexpr std::string_view Modal = "CharacterDifficultyModal";
	std::vector<Control> menu{Make(Modal, "Hell", {700, 600, 300, 60}), Make(Modal, "Normal", {700, 440, 300, 60}),
		Make(Modal, "Nightmare", {700, 520, 300, 60})};
	menu[0].disabled = !hell;
	menu[2].disabled = !nightmare;
	return menu;
}

FrontMenuOrder::Screen Read(const std::vector<Control>& controls, std::string_view cover = {}) {
	const auto screen = FrontMenuOrder::Read(cover, controls);
	Check(screen.has_value(), "the screen has an order");
	return *screen;
}
std::string NameOf(const std::vector<Control>& controls, const FrontMenuOrder::Screen& screen, Id id) {
	for (size_t i = 0; i < controls.size(); ++i)
		if (screen.ids[i] == id) return controls[i].name;
	return {};
}
std::vector<std::string> Names(const std::vector<Control>& controls, const FrontMenuOrder::Screen& screen, size_t list) {
	std::vector<std::string> names;
	for (const Id id : screen.lists[list].stops) names.push_back(NameOf(controls, screen, id));
	return names;
}
Id IdOf(const std::vector<Control>& controls, const FrontMenuOrder::Screen& screen, std::string_view name) {
	for (size_t i = 0; i < controls.size(); ++i)
		if (controls[i].name == name) return screen.ids[i];
	return 0;
}

// Down visits every stop of a list once, in its order, and returns; every move is undone by its opposite.
void Properties(const FrontMenuOrder::Screen& screen) {
	const std::span<const MenuOrder::List> lists = screen.lists;
	for (const auto& list : lists) {
		if (list.stops.empty()) continue;
		Memory memory;
		Id at = list.stops.front();
		for (size_t i = 0; i < list.stops.size(); ++i) {
			Check(at == list.stops[i], "Down walks the list in its order");
			const auto move = MenuOrder::Press(lists, at, Key::Down, {.wrap = true}, memory);
			Check(move.outcome == (list.stops.size() > 1 ? Outcome::Moved : Outcome::Stays), "Down never passes in silence");
			at = move.to;
		}
		Check(at == list.stops.front(), "and comes back to its first");
	}
	constexpr std::pair<Key, Key> Opposites[] = {{Key::Up, Key::Down}, {Key::Down, Key::Up}, {Key::Left, Key::Right},
		{Key::Right, Key::Left}, {Key::NextList, Key::PreviousList}, {Key::PreviousList, Key::NextList}};
	for (const bool wrap : {true, false}) {
		for (const auto& list : lists)
			for (const Id from : list.stops)
				for (const auto& [key, back] : Opposites) {
					Memory memory;
					const auto there = MenuOrder::Press(lists, from, key, {.wrap = wrap}, memory);
					if (there.outcome != Outcome::Moved) {
						Check(there.to == from && there.outcome == Outcome::Stays, "a key that does not move says where it is");
						continue;
					}
					Check(there.to != from, "a move goes somewhere else");
					const auto again = MenuOrder::Press(lists, there.to, back, {.wrap = wrap}, memory);
					Check(again.outcome == Outcome::Moved && again.to == from, "and the opposite key goes back");
				}
	}
}
}

int main() {
	{
		const auto menu = MainMenu(3, true, 1);
		const auto screen = Read(menu);
		Check(screen.mainMenu && screen.lists.size() == 2, "the main menu is two lists");
		Check(Names(menu, screen, 0) == std::vector<std::string>{"ListItem0", "ListItem1", "ListItem2"}, "the characters, in the game's order");
		Check(Names(menu, screen, 1) == std::vector<std::string>{"TCP", "CreateCharacter", "Settings", "DeleteCharacter",
			"ConvertCharacter", "Cinematics", "Credits", "D2RLoaderUpdateButton", "D2RLoaderSettingsButton",
			"D2RLoaderNotificationButton", "Exit"}, "the things to do, by how often, without Play");
		Memory memory;
		Check(memory.Entrance(screen.lists) == IdOf(menu, screen, "ListItem1"), "entered on the chosen character");
		Check(memory.Recall(screen.lists[1]) == IdOf(menu, screen, "TCP"), "the things to do open on Multiplayer");
		Properties(screen);
		Properties(Read(MainMenu()));

		// To the other list and back: the same character.
		for (const Id from : screen.lists[0].stops) {
			for (const auto& [out, back] : {std::pair{Key::NextList, Key::PreviousList}, {Key::NextList, Key::NextList},
					{Key::Right, Key::Left}, {Key::Left, Key::Right}}) {
				Memory left;
				Id at = MenuOrder::Press(screen.lists, from, out, {}, left).to;
				for (int i = 0; i < 4; ++i) at = MenuOrder::Press(screen.lists, at, Key::Down, {}, left).to;
				Check(MenuOrder::Press(screen.lists, at, back, {}, left).to == from, "the list is come back to on the character left");
			}
		}

		// Shuffled and moved, the tables say the same.
		auto moved = menu;
		std::ranges::reverse(moved);
		for (auto& control : moved)
			if (!control.character) control.rect = {control.rect.y, control.rect.x, 10, 10};
		const auto other = Read(moved);
		Check(Names(moved, other, 0) == Names(menu, screen, 0) && Names(moved, other, 1) == Names(menu, screen, 1),
			"where a button is drawn does not order it");
		Check(other.lists[1].stops == screen.lists[1].stops && other.lists[0].stops == screen.lists[0].stops,
			"a control has the same id after the menu is built anew");

		auto unknown = menu;
		unknown.push_back(Make(Panel, "SomethingNew", {1, 1, 10, 10}));
		const auto with = Read(unknown);
		const auto things = Names(unknown, with, 1);
		Check(things.size() == 12 && things[10] == "SomethingNew" && things[11] == "Exit", "an unknown control is reachable, before Exit");
	}
	{
		// Ends: round with wrapping, read again without, and a held key stops at both.
		const auto menu = MainMenu();
		const auto screen = Read(menu);
		const auto first = screen.lists[0].stops.front(), last = screen.lists[0].stops.back();
		Memory memory;
		auto move = MenuOrder::Press(screen.lists, first, Key::Up, {.wrap = true}, memory);
		Check(move.outcome == Outcome::Moved && move.to == last, "Up from the first goes to the last");
		move = MenuOrder::Press(screen.lists, first, Key::Up, {.wrap = false}, memory);
		Check(move.outcome == Outcome::Stays && move.to == first, "without wrapping it stays and is read again");
		for (const bool wrap : {true, false}) {
			move = MenuOrder::Press(screen.lists, last, Key::Down, {.wrap = wrap, .held = true}, memory);
			Check(move.outcome == Outcome::Silent && move.to == last, "a held arrow stops at the end and says nothing");
		}
		move = MenuOrder::Press(screen.lists, first, Key::Down, {.held = true}, memory);
		Check(move.outcome == Outcome::Moved, "a held arrow walks within the list");
		const auto things = screen.lists[1].stops.front();
		Check(MenuOrder::Press(screen.lists, things, Key::Right, {.held = true}, memory).outcome == Outcome::Silent,
			"a held Right stops at the last list");
		Check(MenuOrder::Press(screen.lists, first, Key::Last, {}, memory).to == last, "End is the last of the list");
		Check(MenuOrder::Press(screen.lists, last, Key::Last, {}, memory).outcome == Outcome::Stays, "and says it again there");
		Check(MenuOrder::Press(screen.lists, 12345, Key::Down, {}, memory).outcome == Outcome::Moved, "from no stop a key enters the menu");
		const auto where = MenuOrder::Find(screen.lists, screen.lists[0].stops[1]);
		Check(where && where->list == 0 && where->stop == 1 && where->count == 3, "a stop knows its place");
	}
	{
		// No characters: one list, entered on Create New.
		const auto menu = MainMenu(0);
		const auto screen = Read(menu);
		Memory memory;
		Check(memory.Entrance(screen.lists) == IdOf(menu, screen, "CreateCharacter"), "an empty character list opens on Create New");
		Properties(screen);
		const Id at = memory.Entrance(screen.lists);
		const auto down = MenuOrder::Press(screen.lists, at, Key::Down, {}, memory).to;
		for (const Key key : {Key::NextList, Key::Right})
			Check(MenuOrder::Press(screen.lists, at, key, {}, memory).to == down, "with one list Tab and Right are Down");
		// Before the list is there it is not known to be empty.
		std::vector<Control> shell;
		for (const auto& control : MainMenu())
			if (control.panel == Panel || control.panel == Ribbon) shell.push_back(control);
		const auto early = Read(shell);
		Check(Memory{}.Entrance(early.lists) == IdOf(shell, early, "TCP"), "a menu still arriving is entered on Multiplayer");
	}
	{
		// Twenty characters, most out of view below the screen.
		const auto menu = MainMenu(20, false, 17);
		const auto screen = Read(menu);
		Check(screen.lists[0].stops.size() == 20 && Memory{}.Entrance(screen.lists) == IdOf(menu, screen, "ListItem17"), "every row is listed");
		Properties(screen);
	}
	{
		// A stop that is gone gives its place to what now stands there.
		const auto menu = MainMenu();
		const auto screen = Read(menu);
		Memory memory;
		memory.Stand(screen.lists, screen.lists[0].stops[1]);
		const auto fewer = Read(MainMenu(1));
		Check(memory.Entrance(fewer.lists) == fewer.lists[0].stops.back(), "the successor, or the last");
	}
	{
		for (const std::string_view panel : {"ConfirmationModal", "DeleteCharacterModal"}) {
			const auto menu = Dialog(panel);
			const auto screen = Read(menu, panel);
			Check(screen.gamesEntrance && screen.lists.size() == 1
				&& Names(menu, screen, 0) == std::vector<std::string>{"Confirm", "Dismiss"}, "a dialog is one list in reading order");
			Properties(screen);
			const Id yes = IdOf(menu, screen, "Confirm"), no = IdOf(menu, screen, "Dismiss");
			Memory memory;
			for (const Key key : {Key::Down, Key::Up, Key::Left, Key::Right, Key::NextList, Key::PreviousList})
				Check(MenuOrder::Press(screen.lists, yes, key, {}, memory).to == no, "YES and NO work with any of them");
		}
		for (const bool nightmare : {false, true}) {
			const auto menu = Difficulty(nightmare, false);
			const auto screen = Read(menu, "CharacterDifficultyModal");
			Check(!screen.gamesEntrance && Names(menu, screen, 0) == std::vector<std::string>{"Normal", "Nightmare", "Hell"},
				"the difficulties in their order, unavailable ones in place");
			Check(Memory{}.Entrance(screen.lists) == IdOf(menu, screen, nightmare ? "Nightmare" : "Normal"), "entered on the highest open");
			Properties(screen);
		}
	}
	{
		// On a screen with values Left and Right change them and nothing else.
		const auto screen = Read(MainMenu());
		Memory memory;
		for (const Key key : {Key::Left, Key::Right}) {
			const auto move = MenuOrder::Press(screen.lists, screen.lists[1].stops.front(), key, {.values = true}, memory);
			Check(move.outcome == Outcome::Value && move.to == screen.lists[1].stops.front(), "Left and Right are the value's");
		}
		Check(MenuOrder::Press(screen.lists, screen.lists[0].stops.front(), Key::NextList, {.values = true}, memory).outcome == Outcome::Moved,
			"Tab still goes to the next list");
	}
	{
		// Other screens keep the rule of where things are drawn.
		auto creation = MainMenu();
		creation.push_back(Make("CharacterCreatePanel", "InputText", {0, 0, 10, 10}));
		Check(!FrontMenuOrder::Read("", creation), "character creation has no order yet");
		Check(!FrontMenuOrder::Read("", std::vector<Control>{Make("D2RLoaderMultiplayerPanel", "x", {})}), "nor multiplayer");
		Check(!FrontMenuOrder::Read("SettingsPanel", std::vector<Control>{Make("SettingsPanel", "x", {})}), "nor the options");
		Check(!FrontMenuOrder::Read("DropGoldModal", Dialog("DropGoldModal")), "nor the gold dialog");
		Check(!FrontMenuOrder::Read("", std::vector<Control>{}), "nor nothing");
	}
	Passed();
}
