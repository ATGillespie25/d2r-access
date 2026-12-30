#include "front_part.h"

#include <algorithm>
#include <iterator>

namespace D2RAccess::FrontPart {
namespace {
using MenuPart::Controls;
using MenuPart::Id;
using MenuPart::IdOf;
using MenuPart::Layout;
using MenuPart::List;
using MenuPart::Stop;

constexpr std::string_view Ribbon = "MainMenuButtonRibbon", Characters = "CharacterSelectPanel";
constexpr std::string_view MainPanels[] = {"MainMenuPanel", Ribbon, "MainMenuLinks", "MainMenuLoadingPanel", Characters};
// By how often each is used, not by where the game drew it. The link tile has three names.
constexpr std::string_view Actions[] = {"TCP", "D2RLoaderCharacterEnvironmentWarningIndicator", "CreateCharacter", "Settings",
	"DeleteCharacter", "ConvertCharacter", "Cinematics", "Credits", "RotwButton", "D2RLoaderUpdateButton", "CommunityLinkButton",
	"D2RLoaderSettingsButton", "D2RLoaderNotificationButton", "Exit"};
constexpr std::string_view Multiplayer = Actions[0], Create = "CreateCharacter", Exit = "Exit";
constexpr std::string_view Play = "QuickPlayButton"; // left out: Enter on a character does the same
constexpr std::string_view DifficultyPanel = "CharacterDifficultyModal";
constexpr std::string_view Difficulties[] = {"Normal", "Nightmare", "Hell"};

// The controls a table names, in its order, then the rest in reading order: before the stop named `last`,
// at the end when that is not there.
std::vector<size_t> Ordered(Controls controls, std::span<const size_t> which, std::span<const std::string_view> table,
	std::string_view last = {}) {
	std::vector<size_t> named, rest;
	for (const std::string_view name : table)
		for (const size_t i : which)
			if (controls[i].name == name) named.push_back(i);
	for (const size_t i : which)
		if (std::ranges::find(table, controls[i].name) == table.end()) rest.push_back(i);
	rest = MenuPart::Reading(controls, std::move(rest));
	const auto at = std::ranges::find_if(named, [&](size_t i) { return controls[i].name == last; });
	named.insert(at, rest.begin(), rest.end());
	return named;
}
}

bool OwnsMainMenu(std::string_view panel) { return std::ranges::find(MainPanels, panel) != std::end(MainPanels); }

Layout ReadMainMenu(Controls controls, const MenuPart::Hand&) {
	// Until the ribbon or the characters are there it is only the frame of the menu, and a bar of tabs has no list yet.
	const bool whole = std::ranges::any_of(controls, [](const auto& control) { return control.panel == Characters || control.panel == Ribbon; });
	if (!whole || MenuPart::HasGrid(controls)) return {};
	const auto ids = MenuPart::Ids(controls);
	Layout layout{.keep = MenuPart::Keep::Visit};
	std::vector<size_t> rows, actions;
	bool listShown = false;
	for (size_t i = 0; i < controls.size(); ++i) {
		const bool ofList = controls[i].panel == Characters;
		listShown = listShown || ofList;
		if (ofList && controls[i].kind == UiText::Kind::ListItem) rows.push_back(i);
		else if (controls[i].name != Play) actions.push_back(i);
		else layout.leftOut.push_back(static_cast<int>(i));
	}
	List characters{.id = IdOf("characters")}, things{.id = IdOf("things to do")};
	// The rows are in the game's order, which is down the list.
	for (const size_t i : MenuPart::Reading(controls, rows)) {
		characters.stops.push_back({.id = ids[i], .control = static_cast<int>(i)});
		if (controls[i].chosen) characters.opens = characters.chosen = ids[i];
	}
	// With no row marked as chosen the one the game focuses is it: landing on another would choose that.
	characters.gamesFocus = !characters.chosen;
	// With no characters the first thing to do is to make one. Before the list is there, it is not known.
	const std::string_view opens = listShown && rows.empty() ? Create : Multiplayer;
	for (const size_t i : Ordered(controls, actions, Actions, Exit)) {
		things.stops.push_back({.id = ids[i], .control = static_cast<int>(i)});
		if (controls[i].name == opens) things.opens = ids[i];
	}
	layout.lists = {std::move(characters), std::move(things)};
	return layout;
}

bool OwnsDifficulty(std::string_view panel) { return panel == DifficultyPanel; }

Layout ReadDifficulty(Controls controls, const MenuPart::Hand&) {
	if (MenuPart::HasGrid(controls)) return {};
	const auto ids = MenuPart::Ids(controls);
	std::vector<size_t> all(controls.size());
	for (size_t i = 0; i < all.size(); ++i) all[i] = i;
	List list{.id = IdOf(DifficultyPanel)};
	for (const size_t i : Ordered(controls, all, Difficulties)) list.stops.push_back({.id = ids[i], .control = static_cast<int>(i)});
	// The highest that is open.
	for (const std::string_view name : Difficulties)
		for (const size_t i : all)
			if (controls[i].name == name && !controls[i].disabled) list.opens = ids[i];
	return {.lists = {std::move(list)}};
}
}
