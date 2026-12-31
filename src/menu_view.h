#pragma once

#include "grid_jump.h"
#include "menu_cursor.h"
#include "ui_text.h"

#include <cstdint>
#include <string>
#include <vector>

// The open menu as its parts are shown it: plain data that menu_parts.cpp copies out of MenuModel, so that a part
// can be tested without the game. docs/menus.md
namespace D2RAccess::MenuView {
// A skill under a tab of the skill tree, whether that tab is open or not.
struct TabSkill {
	int skill = -1;
	int row = -1, column = -1; // as its button is named, from 0; -1 for one with no place in a grid
	int level = 0;             // the number on its icon, 0 with none
	bool disabled = false;     // the game has its button off
};
struct Control {
	std::string panel, name;
	UiText::Kind kind = UiText::Kind::Other;
	MenuCursor::Rect rect;
	bool disabled = false;
	bool chosen = false; // a row that its list has chosen
	bool value = false;  // a slider, or an option that steps: Left and Right change it
	// A control of several places: a grid of items, the belt, a bar of tabs. Width 0 for any other.
	GridJump::Grid grid;
	std::vector<uint32_t> units; // the id of each of the grid's items, or of the one a slot holds; 0 when unknown
	int openTab = -1;            // of a bar of tabs: the one that is open
	int skill = -1;              // what a skill's icon stands for
	bool belt = false;           // the belt, whose cells the game counts from the bottom row up
	int stock = -1;              // of a slot that holds a stack by kind: how many; -1 for any other control
	std::string text;            // words the game draws with it that a list is named by: the open tab, its page; a skill's name
	std::vector<std::string> names; // of a grid's items, while one is in hand
	// The skill tree's. A skill's: the tab it is under, by name, and the key that casts it.
	std::string tab, key;
	int level = 0;          // the number on a skill's icon
	// A tab's: its skills, and what the tree says of the points left.
	std::vector<TabSkill> skills;
	std::string remaining;  // "1 Skill Choice Remaining"
	bool saysNone = false;  // whether that is said on opening with none left
	int points = -1;        // on a skill and a tab: the skill points unspent, -1 when unknown
	int characterLevel = 0; // on a skill
};
}
