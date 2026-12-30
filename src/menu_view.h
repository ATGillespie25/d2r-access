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
};
}
