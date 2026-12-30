#include "front_menu_order.h"

#include "dialog_answer.h"

#include <algorithm>
#include <iterator>
#include <map>

namespace D2RAccess::FrontMenuOrder {
namespace {
using MenuOrder::Id;

constexpr std::string_view Ribbon = "MainMenuButtonRibbon", Characters = "CharacterSelectPanel";
constexpr std::string_view MainMenu[] = {"MainMenuPanel", Ribbon, "MainMenuLinks", "MainMenuLoadingPanel", Characters};
// By how often each is used, not by where the game drew it. The link tile has three names.
constexpr std::string_view Actions[] = {"TCP", "D2RLoaderCharacterEnvironmentWarningIndicator", "CreateCharacter", "Settings",
	"DeleteCharacter", "ConvertCharacter", "Cinematics", "Credits", "RotwButton", "D2RLoaderUpdateButton", "CommunityLinkButton",
	"D2RLoaderSettingsButton", "D2RLoaderNotificationButton", "Exit"};
constexpr std::string_view Multiplayer = Actions[0], Create = "CreateCharacter", Exit = "Exit";
constexpr std::string_view Play = "QuickPlayButton"; // left out: Enter on a character does the same
constexpr std::string_view Difficulty = "CharacterDifficultyModal";
constexpr std::string_view Difficulties[] = {"Normal", "Nightmare", "Hell"};
constexpr std::string_view Gold = "DropGoldModal"; // the stash's, with a number to type

// FNV-1a: an id that the same name has again after the menu is built anew.
Id Hash(std::string_view text) {
	Id hash = 14695981039346656037ull;
	for (const char c : text) hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ull;
	return hash ? hash : 1;
}
std::vector<Id> Ids(std::span<const Control> controls) {
	std::vector<Id> ids;
	std::map<std::string, int> seen;
	for (const auto& control : controls) {
		const std::string name = control.panel + '/' + control.name;
		ids.push_back(Hash(name + '#' + std::to_string(seen[name]++)));
	}
	return ids;
}

// Rows from the top, each from the left. A row is what overlaps the middle of its first in height.
std::vector<size_t> Reading(std::span<const Control> controls, std::vector<size_t> which) {
	const auto middle = [&](size_t i) { return controls[i].rect.y + controls[i].rect.height / 2; };
	std::ranges::stable_sort(which, {}, middle);
	for (size_t first = 0; first < which.size();) {
		const auto& top = controls[which[first]].rect;
		size_t end = first + 1;
		while (end < which.size() && middle(which[end]) < top.y + top.height) ++end;
		std::ranges::stable_sort(which.begin() + first, which.begin() + end, {}, [&](size_t i) { return controls[i].rect.x; });
		first = end;
	}
	return which;
}

// The controls a table names, in its order, then the rest in reading order: before the stop named `last`,
// at the end when that is not there.
std::vector<size_t> Ordered(std::span<const Control> controls, std::span<const size_t> which, std::span<const std::string_view> table,
	std::string_view last = {}) {
	std::vector<size_t> named, rest;
	for (const std::string_view name : table)
		for (const size_t i : which)
			if (controls[i].name == name) named.push_back(i);
	for (const size_t i : which)
		if (std::ranges::find(table, controls[i].name) == table.end()) rest.push_back(i);
	rest = Reading(controls, std::move(rest));
	const auto at = std::ranges::find_if(named, [&](size_t i) { return controls[i].name == last; });
	named.insert(at, rest.begin(), rest.end());
	return named;
}

Screen Dialog(std::string_view cover, std::span<const Control> controls) {
	Screen screen{.ids = Ids(controls)};
	std::vector<size_t> all(controls.size());
	for (size_t i = 0; i < all.size(); ++i) all[i] = i;
	MenuOrder::List list{.id = Hash(cover)};
	const bool difficulty = cover == Difficulty;
	for (const size_t i : difficulty ? Ordered(controls, all, Difficulties) : Reading(controls, all)) list.stops.push_back(screen.ids[i]);
	// The highest difficulty that is open.
	if (difficulty)
		for (const std::string_view name : Difficulties)
			for (const size_t i : all)
				if (controls[i].name == name && !controls[i].disabled) list.opens = screen.ids[i];
	screen.gamesEntrance = !difficulty;
	screen.lists = {std::move(list)};
	return screen;
}

Screen Main(std::span<const Control> controls) {
	Screen screen{.ids = Ids(controls), .mainMenu = true};
	std::vector<size_t> rows, actions;
	bool listShown = false;
	for (size_t i = 0; i < controls.size(); ++i) {
		listShown = listShown || controls[i].panel == Characters;
		if (controls[i].character) rows.push_back(i);
		else if (controls[i].name != Play) actions.push_back(i);
	}
	MenuOrder::List characters{.id = Hash("characters")}, things{.id = Hash("things to do")};
	// The rows are in the game's order, which is down the list.
	for (const size_t i : Reading(controls, rows)) {
		characters.stops.push_back(screen.ids[i]);
		if (controls[i].chosen) characters.opens = screen.chosen = screen.ids[i];
	}
	screen.characters = rows.size();
	// With no characters the first thing to do is to make one. Before the list is there, it is not known.
	const std::string_view opens = listShown && rows.empty() ? Create : Multiplayer;
	for (const size_t i : Ordered(controls, actions, Actions, Exit)) {
		things.stops.push_back(screen.ids[i]);
		if (controls[i].name == opens) things.opens = screen.ids[i];
	}
	screen.lists = {std::move(characters), std::move(things)};
	return screen;
}
}

std::optional<Screen> Read(std::string_view cover, std::span<const Control> controls) {
	if (controls.empty()) return std::nullopt;
	if (!cover.empty()) {
		if (!cover.ends_with(DialogAnswer::ModalSuffix) || cover == Gold) return std::nullopt;
		return Dialog(cover, controls);
	}
	bool main = false;
	for (const auto& control : controls) {
		// Anything else open beside the menu's own panels, as character creation is, has its own rules.
		if (std::ranges::find(MainMenu, control.panel) == std::end(MainMenu)) return std::nullopt;
		main = main || control.panel == Characters || control.panel == Ribbon;
	}
	if (!main) return std::nullopt;
	return Main(controls);
}
}
