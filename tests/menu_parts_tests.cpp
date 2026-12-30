// Every part of the menu's table over menus it has, with the properties all menus share (menu_properties.h), and what
// is particular to each. A part that is added to the table without a menu here fails. Links the plugin's own objects.
#include "generated/skill_tree.h"
#include "menu_parts.h"
#include "menu_properties.h"
#include "skill_tree_lists.h"

#include <algorithm>
#include <functional>
#include <map>

using namespace D2RAccess;
using MenuOrder::Key;
using MenuProperties::Player;
using MenuProperties::Still;
using MenuLayer::Spot;
using MenuView::Control;

namespace {
constexpr std::string_view Panel = "MainMenuPanel", Ribbon = "MainMenuButtonRibbon", Select = "CharacterSelectPanel",
	Links = "MainMenuLinks", Modal = "CharacterDifficultyModal";
using Names = std::vector<std::string>;

Control Make(std::string_view panel, std::string name, MenuCursor::Rect rect) {
	return {.panel = std::string(panel), .name = std::move(name), .kind = UiText::Kind::Button, .rect = rect};
}
Control Row(int index, bool chosen = false) {
	Control row = Make(Select, "ListItem" + std::to_string(index), {1559, 36 + 92 * index, 306, 92});
	row.kind = UiText::Kind::ListItem;
	row.chosen = chosen;
	return row;
}

// The main menu as the owner's log of 2026-12-30 had it at 12:26:22, with the link tile of 12:26:23.
Still MainMenu(int characters = 3, bool link = false, int chosen = 0) {
	Still menu{.view = {
		Make(Panel, "QuickPlayButton", {605, 933, 304, 72}), Make(Panel, "D2RLoaderSettingsButton", {734, 1009, 46, 44}),
		Make(Panel, "TCP", {1010, 933, 304, 72}), Make(Panel, "D2RLoaderNotificationButton", {1440, 33, 64, 64}),
		Make(Ribbon, "Settings", {83, 410, 235, 59}), Make(Ribbon, "Cinematics", {83, 480, 235, 59}),
		Make(Ribbon, "Credits", {83, 550, 235, 59}), Make(Ribbon, "Exit", {83, 620, 235, 59}),
		Make(Select, "CreateCharacter", {1602, 908, 235, 59}), Make(Select, "DeleteCharacter", {1640, 990, 46, 44}),
		Make(Select, "ConvertCharacter", {1752, 990, 46, 44}),
	}, .open = {std::string(Panel), std::string(Ribbon), std::string(Links), std::string(Select)}};
	for (int i = 0; i < characters; ++i) menu.view.push_back(Row(i, i == chosen));
	if (link) menu.view.push_back(Make(Links, "D2RLoaderUpdateButton", {429, 161, 235, 59}));
	return menu;
}
Still Dialog(std::string_view panel) {
	return {.view = {Make(panel, "Dismiss", {959, 556, 265, 51}), Make(panel, "Confirm", {686, 558, 265, 51})}, .open = {std::string(Panel), std::string(panel)}};
}
Still Difficulty(bool nightmare, bool hell) {
	Still menu{.view = {Make(Modal, "Hell", {700, 600, 300, 60}), Make(Modal, "Normal", {700, 440, 300, 60}),
		Make(Modal, "Nightmare", {700, 520, 300, 60})}, .open = {std::string(Panel), std::string(Modal)}};
	menu.view[0].disabled = !hell;
	menu.view[2].disabled = !nightmare;
	return menu;
}

constexpr std::string_view Bag = "PlayerInventoryExpansionLayout", Bank = "BankExpansionLayout", Hud = "HUDPanel";
using Items = std::vector<GridJump::Item>;
using MenuLayer::Hand;

Control Grid(std::string_view panel, int width, int height, Items items, uint32_t unit, std::string name = "grid") {
	Control grid = Make(panel, std::move(name), {0, 0, 10, 10});
	grid.kind = UiText::Kind::InventoryGrid;
	for (size_t i = 0; i < items.size(); ++i) grid.units.push_back(unit + static_cast<uint32_t>(i));
	grid.grid = {width, height, std::move(items)};
	return grid;
}
// A 2 by 2 helm, a charm, a 1 by 3 spear and a 2 by 1 belt.
const Items Some{{0, 0, 2, 2}, {4, 0, 1, 1}, {9, 0, 1, 3}, {2, 3, 2, 1}};
Still Bagged(Items items, bool belt = true, Hand hand = {}) {
	Still menu{.open = {std::string(Hud), std::string(Bag)}, .hand = hand};
	menu.view.push_back(Grid(Bag, 10, 4, std::move(items), 100));
	if (hand.full) menu.view[0].names.assign(menu.view[0].grid.items.size(), "Cap");
	for (const char* name : {"slot_feet", "slot_head", "slot_torso", "slot_right_arm", "close", "gold_button", "gold_amount_tooltip",
		"weaponswap_right_arm"}) menu.view.push_back(Make(Bag, name, {0, 0, 10, 10}));
	if (belt) {
		menu.view.push_back(Grid(Hud, 4, 2, {}, 0, "Belt"));
		menu.view.back().belt = true;
	}
	return menu;
}
Items Full() {
	Items items;
	for (int y = 0; y < 4; ++y)
		for (int x = 0; x < 10; ++x) items.push_back({x, y, 1, 1});
	return items;
}
// The stash beside the bag. `stock` of each of three slots makes it a gem tab.
Still Stashed(Items items, std::vector<int> stock = {}, Hand hand = {}) {
	Still menu = Bagged(Some, false, hand);
	menu.open.insert(menu.open.begin() + 1, std::string(Bank));
	Control tabs = Make(Bank, "BankTabs", {0, 0, 10, 10});
	tabs.kind = UiText::Kind::Tabs;
	tabs.text = stock.empty() ? "Personal" : "Gems";
	menu.view.push_back(tabs);
	menu.view.push_back(Make(Bank, "gold_withdraw", {0, 0, 10, 10}));
	if (stock.empty()) menu.view.push_back(Grid(Bank, 16, 13, std::move(items), 500));
	for (size_t i = 0; i < stock.size(); ++i) {
		Control slot = Make(Bank, "r0" + std::to_string(i + 1), {0, 0, 10, 10});
		slot.kind = UiText::Kind::InventoryItem;
		slot.stock = stock[i];
		menu.view.push_back(slot);
	}
	return menu;
}
const Hand Held2x3{true, 2, 3}, Held1x1{true, 1, 1}, Unknown{true, 0, 0};

// The menus of each part, by its name in the table.
const std::map<std::string_view, std::vector<Still>> Menus{
	{"main menu", {MainMenu(), MainMenu(3, true, 1), MainMenu(0), MainMenu(1), MainMenu(20, false, 17), MainMenu(3, false, -1)}},
	{"difficulty", {Difficulty(false, false), Difficulty(true, true)}},
	{"reading order", {Dialog("ConfirmationModal"), Dialog("DeleteCharacterModal")}},
	{"items", {Bagged(Some), Bagged({}), Bagged(Full()), Bagged(Some, true, Held2x3), Bagged(Some, true, Held1x1), Bagged(Some, true, Unknown),
		Stashed(Some), Stashed({}), Stashed(Some, {}, Held2x3), Stashed({}, {0, 3, 1}), Stashed({}, {0, 0, 0}), Stashed({}, {0, 3, 1}, Held1x1)}},
};

// The skill tree of one class, drawn as the game does: the tabs left to right with page 3 first, and only the open
// tab's buttons among the controls. A click on a tab opens it.
constexpr std::string_view Skills = "SkillsTreePanel";
struct Tree {
	int playerClass = 0, page = 3;
	int points = 1, characterLevel = 99;
	std::map<int, int> levels;   // by skill id
	std::vector<int> off;        // the skills the game has off
	std::vector<std::string> open{std::string(Skills)};
	Hand hand{};

	int Level(int skill) const { const auto at = levels.find(skill); return at == levels.end() ? 0 : at->second; }
	bool Off(int skill) const { return points == 0 || std::ranges::find(off, skill) != off.end(); }
	static std::string Remaining(int count) { return std::to_string(count) + " Skill Choices Remaining"; }
	std::vector<Control> View() const {
		std::vector<Control> view;
		for (int tab = 1; tab <= Generated::SkillTreePages; ++tab) {
			Control button = Make(Skills, "Tab" + std::to_string(tab - 1), {(Generated::SkillTreePages - tab) * 100, 0, 90, 40});
			button.kind = UiText::Kind::TabButton;
			button.text = "Page " + std::to_string(tab);
			button.chosen = tab == page;
			button.points = points;
			button.remaining = Remaining(points);
			for (const auto& one : Generated::SkillTree)
				if (one.playerClass == playerClass && one.page == tab)
					button.skills.push_back({one.skill, one.row - 1, one.column - 1, Level(one.skill), Off(one.skill)});
			view.push_back(std::move(button));
		}
		for (const char* name : {"Cancel", "Tooltip"}) view.push_back(Make(Skills, name, {900, 900, 10, 10}));
		for (const auto& one : Generated::SkillTree) {
			if (one.playerClass != playerClass || one.page != page) continue;
			Control skill = Make(Skills, "skill" + std::to_string(one.skill), {one.column * 100, 100 + one.row * 100, 90, 90});
			skill.skill = one.skill;
			skill.text = "Skill " + std::to_string(one.skill);
			skill.tab = "Tab" + std::to_string(page - 1);
			skill.level = Level(one.skill);
			skill.disabled = Off(one.skill);
			skill.points = points;
			skill.characterLevel = characterLevel;
			view.push_back(std::move(skill));
		}
		std::ranges::reverse(view);
		return view;
	}
	void Click(Spot tab) {
		const auto name = View()[static_cast<size_t>(tab.control)].name;
		Check(name.starts_with("Tab"), "only a tab is clicked to get to a list");
		page = name.back() - '0' + 1;
	}
};
std::vector<const Generated::TreeSkill*> PageOf(int playerClass, int page) {
	std::vector<const Generated::TreeSkill*> skills;
	for (const auto& one : Generated::SkillTree)
		if (one.playerClass == playerClass && one.page == page) skills.push_back(&one);
	return skills;
}

void SkillTrees() {
	using Kind = MenuLayer::Acted::Kind;
	const auto parts = MenuParts::Table();
	for (int playerClass = 0; playerClass < Generated::SkillTreeClasses; ++playerClass)
		for (int page = 1; page <= Generated::SkillTreePages; ++page)
			for (const int points : {0, 2}) {
				Tree tree{.playerClass = playerClass, .page = page, .points = points};
				const auto player = MenuProperties::All(parts, tree);
				Check(player.menu.Lost().empty() && player.menu.Lists().size() == 3, "three tabs, three lists");
				Check(player.menu.Lists()[0]->name == "Page 3" && player.menu.Lists()[2]->name == "Page 1", "as the game draws them, left to right");
				for (const auto* list : player.menu.Lists())
					Check(list->stops.size() == PageOf(playerClass, list->name.back() - '0').size(), "every skill of the tab");
			}

	const auto first = PageOf(0, 3);
	const int a = first[0]->skill, b = first[1]->skill;
	{
		Tree tree{.points = 0};
		Player<Tree> player(parts, tree);
		Check(player.heading == "Page 3", "with no points the tab is named: " + player.heading);
		Check(player.menu.Line(player.at) == "Skill " + std::to_string(a) + ", 0", "name and level: " + player.menu.Line(player.at));
		Check(player.menu.Where(player.at) == "1/" + std::to_string(first.size()) + ", Page 3, Row " + std::to_string(first[0]->row) + ", column "
			+ std::to_string(first[0]->column) + ", 0 Skill Choices Remaining", "where it is: " + player.menu.Where(player.at));
		const auto acted = player.menu.Act(player.at, {.now = 5000});
		Check(acted.kind == Kind::Say && acted.say == "0 Skill Choices Remaining" && !player.menu.Asking(), "no points, said and no click");
		const auto next = player.menu.Next(player.at, false);
		Check(next.kind == MenuLayer::Usable::Kind::Say && next.say == "0 Skill Choices Remaining", "U with none");
	}
	{
		// Points, and only a skill under another tab can take one: the tree opens on it, its tab opening for it.
		const auto other = PageOf(0, 1);
		const int wanted = other[2]->skill;
		Tree tree{.points = 1};
		for (const auto& one : Generated::SkillTree)
			if (one.playerClass == 0 && one.skill != wanted) tree.off.push_back(one.skill);
		Player<Tree> player(parts, tree);
		Check(player.world.page == 1 && player.menu.Line(player.at) == "Skill " + std::to_string(wanted) + ", 0",
			"opened on the skill that can take it: " + player.menu.Line(player.at));
		Check(player.heading == "1 Skill Choices Remaining. Page 1", "the points are said first: " + player.heading);
		Check(player.menu.Next(player.at, false).kind == MenuLayer::Usable::Kind::Stays, "U has nowhere else to go");
		player.world.off.push_back(wanted);
		player.Look();
		Check(player.menu.Next(player.at, false).say == "No skill can take a point", "and says when none can");
	}
	{
		// U goes through the tabs, one skill that can take a point after another.
		const int far = PageOf(0, 2)[0]->skill;
		Tree tree{.points = 3};
		for (const auto& one : Generated::SkillTree)
			if (one.playerClass == 0 && one.skill != a && one.skill != b && one.skill != far) tree.off.push_back(one.skill);
		Player<Tree> player(parts, tree);
		std::vector<std::string> visited{player.menu.Line(player.at)};
		for (int i = 0; i < 3; ++i) {
			const auto next = player.menu.Next(player.at, false);
			Check(next.kind == MenuLayer::Usable::Kind::Moved || next.kind == MenuLayer::Usable::Kind::Turn, "U moves");
			if (next.kind == MenuLayer::Usable::Kind::Turn) { player.world.Click(next.to); player.Look(); }
			else { player.at = next.to; (void)player.menu.Stand(player.at); }
			visited.push_back(player.menu.Line(player.at));
		}
		Check(visited[0] == visited[3] && visited[0] != visited[1] && visited[1] != visited[2], "three skills and round");
	}
	{
		// The two presses.
		Tree tree{.points = 2, .characterLevel = 1};
		tree.levels[a] = 3;
		Player<Tree> player(parts, tree);
		Check(player.menu.Line(player.at) == "Skill " + std::to_string(a) + ", 3", "the highest, of those that can take a point");
		Check(player.menu.AtOnce(player.at), "Enter is the cursor's at once");
		uint64_t now = 5000;
		auto acted = player.menu.Act(player.at, {.now = now});
		Check(acted.kind == Kind::Say && acted.say == "Level 4? Press again", "the first asks: " + acted.say);
		player.menu.KeysUp();
		for (const MenuPart::Press other : {MenuPart::Press{.button = MenuPart::Button::Right}, MenuPart::Press{.with = {.shift = true}},
				MenuPart::Press{.with = {.control = true}}}) {
			acted = player.menu.Act(player.at, other);
			Check(acted.kind == Kind::Say && acted.say == "unavailable", "Shift, Ctrl and right clicks are not sent");
		}
		(void)player.menu.Act(player.at, {.now = now});
		player.menu.KeysUp();
		player.world.points = 1;
		player.Look();
		acted = player.menu.Act(player.at, {.now = now += 1000});
		Check(acted.kind == Kind::Say, "points that changed are asked about again");
		player.menu.KeysUp();
		Check(player.menu.Act(player.at, {.now = now += 1000}).kind == Kind::Click, "the second spends");
		SkillTreeLists::SetAsk(false);
		Check(player.menu.Act(player.at, {.now = now += 1000}).kind == Kind::Click, "switched off, the first press spends");
		player.world.off = {a};
		player.Look();
		acted = player.menu.Act(player.at, {.now = now += 1000});
		Check(acted.kind == Kind::Say && acted.say == "unavailable", "but a skill the game has off is never clicked");
		SkillTreeLists::SetAsk(true);
	}
	{
		// What is in the way, told only when the game has the skill off and there is a point to give it.
		const Generated::TreeSkill* needing = nullptr;
		for (const auto* one : first)
			if (one->required[0] != Generated::NoRequiredSkill && one->level > 1) { needing = one; break; }
		Check(needing != nullptr, "a skill that needs another");
		const auto lineOf = [&](Tree tree) {
			Player<Tree> player(parts, std::move(tree));
			for (size_t i = 0; i < first.size() && first[i] != needing; ++i) (void)player.Press(Key::Down);
			return player.menu.Line(player.at);
		};
		const std::string name = "Skill " + std::to_string(needing->skill) + ", 0";
		Tree young{.points = 1, .characterLevel = 1, .off = {needing->skill}};
		Check(lineOf(young) == name + ", Needs: level " + std::to_string(needing->level), "the level: " + lineOf(young));
		young.characterLevel = 99;
		const std::string missing = lineOf(young);
		Check(missing.starts_with(name + ", Needs: Skill " + std::to_string(needing->required[0])), "else the skills: " + missing);
		young.points = 0;
		Check(lineOf(young) == name, "with no points nothing is in the way of one skill more than another");
	}
	{
		using SkillTreeLists::Gain;
		const std::vector<std::string> lines{"Fire Bolt", "Current Skill Level: 1", "Fire Damage: 3-6", "Next Level", "Fire Damage: 4-8",
			"Mana Cost: 2.5", "Fire Bolt Receives Bonuses From:", "Fire Ball: +16%"};
		Check(Gain(lines, "Next Level", "First Level", "%s Receives Bonuses From:") == "Next Level. Fire Damage: 4-8. Mana Cost: 2.5",
			"what the next point gives: " + Gain(lines, "Next Level", "First Level", "%s Receives Bonuses From:"));
		Check(Gain(lines, "Niveau suivant", "", "%s Receives Bonuses From:").empty(), "without its heading nothing is made up");
	}
}

Player<Still> Open(Still menu, Spot games = {}) { return {MenuParts::Table(), std::move(menu), games}; }
Names NamesOf(const Player<Still>& player, size_t list) {
	Names names;
	const auto view = player.world.View();
	const auto* lists = player.menu.Lists()[list];
	for (const auto& stop : lists->stops) names.push_back(view[static_cast<size_t>(player.menu.ControlOf(*lists, stop))].name);
	return names;
}
Spot SpotOf(const Still& menu, std::string_view name) {
	const auto at = std::ranges::find(menu.view, name, &Control::name);
	return {static_cast<int>(at - menu.view.begin())};
}
bool Holds(Still menu) {
	MenuLayer::Menu layer;
	layer.Read(MenuParts::Table(), menu.view, menu.open);
	return layer.Holds();
}
}

int main() {
	for (const auto& part : MenuParts::Table()) {
		if (std::string_view(part.name) == "skill tree") continue; // its menus open tabs (SkillTrees)
		const auto menus = Menus.find(part.name);
		Check(menus != Menus.end(), std::string("every part has a menu here: ") + part.name);
		for (const auto& menu : menus->second) {
			const auto player = MenuProperties::All(MenuParts::Table(), menu);
			Check(player.menu.Lost().empty(), "and lists all that is on it");
		}
	}
	SkillTrees();
	{
		const auto menu = Open(MainMenu(3, true, 1));
		Check(NamesOf(menu, 0) == Names{"ListItem0", "ListItem1", "ListItem2"}, "the characters, in the game's order");
		Check(NamesOf(menu, 1) == Names{"TCP", "CreateCharacter", "Settings", "DeleteCharacter", "ConvertCharacter", "Cinematics", "Credits",
			"D2RLoaderUpdateButton", "D2RLoaderSettingsButton", "D2RLoaderNotificationButton", "Exit"}, "the things to do, by how often, without Play");
		Check(menu.Name() == "ListItem1", "entered on the chosen character");
		Check(menu.heading.empty(), "its lists have no names to say");
		auto player = menu;
		(void)player.Press(Key::NextList);
		Check(player.Name() == "TCP" && player.menu.Where(player.at) == "1/11", "the things to do open on Multiplayer");

		// Shuffled and moved, the tables say the same.
		auto moved = MainMenu(3, true, 1);
		std::ranges::reverse(moved.view);
		for (auto& control : moved.view)
			if (control.kind != UiText::Kind::ListItem) control.rect = {control.rect.y, control.rect.x, 10, 10};
		const auto other = Open(moved);
		Check(NamesOf(other, 0) == NamesOf(menu, 0) && NamesOf(other, 1) == NamesOf(menu, 1), "where a button is drawn does not order it");
		auto shuffled = menu;
		(void)shuffled.Press(Key::Down);
		shuffled.world = moved;
		shuffled.Look();
		Check(shuffled.Name() == "ListItem2", "the cursor stays on its control when the menu is built anew");

		auto unknown = MainMenu();
		unknown.view.push_back(Make(Panel, "SomethingNew", {1, 1, 10, 10}));
		const auto things = NamesOf(Open(unknown), 1);
		Check(things.size() == 11 && things[9] == "SomethingNew" && things[10] == "Exit", "an unknown control is reachable, before Exit");
	}
	{
		Check(Open(MainMenu(0)).Name() == "CreateCharacter", "an empty character list opens on Create New");
		// Before the list is there it is not known to be empty.
		auto shell = MainMenu();
		std::erase_if(shell.view, [](const Control& control) { return control.panel == Select; });
		Check(Open(shell).Name() == "TCP", "a menu still arriving is entered on Multiplayer");
		std::erase_if(shell.view, [](const Control& control) { return control.panel == Ribbon; });
		Check(!Holds(shell), "with only its frame there it has no order");
		// Unmarked, the row the game focuses is the one: landing on another would choose it.
		const auto unmarked = MainMenu(3, false, -1);
		Check(Open(unmarked, SpotOf(unmarked, "ListItem2")).Name() == "ListItem2", "a list with no chosen row opens on the focus");
		Check(Open(unmarked, SpotOf(unmarked, "Exit")).Name() == "ListItem0", "which has to be one of its rows");
	}
	{
		auto player = Open(Bagged(Some));
		Check(player.heading == "Inventory, items: 4" && player.menu.Where(player.at) == "1/5, Inventory, Row 1, column 1, 2 columns by 2 rows",
			"entered on the bag's first item, with its cell on request: " + player.heading + " / " + player.menu.Where(player.at));
		(void)player.Press(Key::Down);
		(void)player.Press(Key::Down);
		Check(player.menu.Where(player.at) == "3/5, Inventory, Row 1, column 10, 1 column by 3 rows", "one stop an item, in reading order");
		const auto room = player.menu.Next(player.at, false);
		Check(room.kind == MenuLayer::Usable::Kind::Say && room.say == "Room for 4 by 4. Free: 30", "U with an empty hand: " + room.say);
		(void)player.Press(Key::NextList);
		Check(NamesOf(player, 1) == Names{"slot_head", "slot_torso", "slot_right_arm", "slot_feet"}, "what is worn, from the head down");
		Check(player.heading == "Equipment" && player.Name() == "slot_head", "then what is worn");
		(void)player.Press(Key::NextList);
		Check(player.heading == "Belt" && player.at.cell == GridJump::Cell{0, 1}, "then the belt, on key 1, drawn at the bottom");

		auto empty = Open(Bagged({}));
		Check(empty.menu.Line(empty.at) == "Empty" && empty.menu.Next(empty.at, false).say == "Room for 10 by 4. Free: 40", "an empty bag");
		auto full = Open(Bagged(Full()));
		Check(full.menu.Next(full.at, false).say == "Full", "a full one");

		auto holding = Open(Bagged(Some, true, Held2x3));
		Check(holding.menu.Line(holding.at) == "Free, row 1, column 3", "an item in hand starts where it fits: " + holding.menu.Line(holding.at));
		(void)holding.Press(Key::Left);
		Check(holding.menu.Line(holding.at) == "Over Cap, row 1, column 2", "and says what it lies over: " + holding.menu.Line(holding.at));
		const auto next = holding.menu.Next(holding.at, false);
		Check(next.kind == MenuLayer::Usable::Kind::Moved && next.to.cell == GridJump::Cell{2, 0}, "U goes to the next place that is free");
		auto crowded = Open(Bagged(Full(), true, Held1x1));
		Check(crowded.menu.Next(crowded.at, false).kind == MenuLayer::Usable::Kind::NoRoom, "or says there is none");

		Check(Open(Stashed(Some)).heading == "Stash, Personal. Inventory, items: 4", "with the stash open its tab is said first");
		Check(Open(Stashed(Some, {}, Held1x1)).heading == "Stash, Personal. Inventory, items: 4", "with an item in hand too");
		// An empty slot's words are the readers': the slot's name, then "Empty".
		auto worn = Open(Bagged(Some));
		(void)worn.Press(Key::NextList);
		Check(worn.menu.Line(worn.at).empty(), "a slot is left to the readers to name");

		auto gems = Open(Stashed({}, {0, 3, 1}));
		(void)gems.Press(Key::PreviousList);
		Check(gems.heading == "Stash, Gems" && NamesOf(gems, 0) == Names{"r02", "r03", "gold_withdraw"}, "a gem tab lists what there is some of");
		auto none = Open(Stashed({}, {0, 0, 0}));
		(void)none.Press(Key::PreviousList);
		Check(none.menu.Line(none.at) == "Empty" && NamesOf(none, 0) == Names{"r01", "gold_withdraw"}, "and says when it has nothing");
	}
	{
		// A dialog over the main menu does not touch where the menu was left, even if that is built anew under it.
		for (const bool rebuilt : {false, true}) {
			auto player = Open(MainMenu());
			(void)player.Press(Key::NextList);
			(void)player.Press(Key::Last);
			const auto left = player.at;
			auto dialog = Dialog("ConfirmationModal");
			dialog.open = {std::string(Panel), std::string(Select), "ConfirmationModal"};
			player.world = dialog;
			player.at = {};
			player.Look();
			(void)player.Press(Key::Down);
			(void)player.Press(Key::Down);
			player.world = MainMenu();
			player.at = {};
			player.Look(rebuilt ? Spot{} : left);
			Check(player.Name() == "Exit", "the button left is come back to");
			(void)player.Press(Key::NextList);
			Check(player.Name() == "ListItem0", "and so is the character");
			// The dialog opens afresh each time.
			player.world = dialog;
			player.at = {};
			player.Look();
			Check(player.Name() == "Confirm", "nothing is remembered of the dialog's last time");
		}
	}
	{
		// The character under the cursor is deleted: the row the game chose.
		auto player = Open(MainMenu(3, false, 2));
		player.world = MainMenu(2, false, 0);
		player.Look();
		Check(player.Name() == "ListItem0", "a list with fewer rows is on the chosen one");
		// On the button instead, the cursor stays, and the list is come back to on that row.
		player = Open(MainMenu(3, false, 2));
		(void)player.Press(Key::NextList);
		player.world = MainMenu(2, false, 0);
		player.Look();
		Check(player.Name() == "TCP", "a cursor elsewhere stays there");
		(void)player.Press(Key::PreviousList);
		Check(player.Name() == "ListItem0", "and finds the chosen row on its way back");
		player.menu.Release();
		player.at = {};
		player.Look();
		Check(player.Name() == "ListItem0", "a new visit starts over");
	}
	{
		for (const std::string_view panel : {"ConfirmationModal", "DeleteCharacterModal"}) {
			const auto menu = Dialog(panel);
			Check(NamesOf(Open(menu), 0) == Names{"Confirm", "Dismiss"}, "a dialog is one list in reading order");
			Check(Open(menu, SpotOf(menu, "Dismiss")).Name() == "Dismiss", "entered where the game's focus is");
			for (const Key key : {Key::Down, Key::Up, Key::Left, Key::Right, Key::NextList, Key::PreviousList}) {
				auto player = Open(menu);
				(void)player.Press(key);
				Check(player.Name() == "Dismiss", "YES and NO work with any of them");
			}
		}
		for (const bool nightmare : {false, true}) {
			const auto menu = Difficulty(nightmare, false);
			const auto player = Open(menu, SpotOf(menu, "Normal"));
			Check(NamesOf(player, 0) == Names{"Normal", "Nightmare", "Hell"}, "the difficulties in their order, unavailable ones in place");
			Check(player.Name() == (nightmare ? "Nightmare" : "Normal"), "entered on the highest open");
		}
	}
	{
		// Other screens keep the rule of where things are drawn.
		auto creation = MainMenu();
		creation.view.push_back(Make("CharacterCreatePanel", "InputText", {0, 0, 10, 10}));
		Check(!Holds(creation), "one panel with no part, and the whole menu is not the layer's");
		for (const auto* panel : {"D2RLoaderMultiplayerPanel", "SettingsPanel", "DropGoldModal", "CharacterStatsPanel"})
			Check(!Holds({.view = {Make(panel, "x", {})}, .open = {panel}}), std::string("no part has this yet: ") + panel);
		Check(!Holds({}), "nor nothing");
		auto tabs = Dialog("ConfirmationModal");
		tabs.view[0].grid = {3, 1, {}};
		Check(!Holds(tabs), "nor a dialog with a bar of tabs");
	}
	Passed();
}
