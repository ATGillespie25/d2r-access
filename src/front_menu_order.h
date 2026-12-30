#pragma once

#include "menu_cursor.h"
#include "menu_order.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The order of the screens before a game, and of dialogs anywhere: which lists each has (menu_order.h) and
// where it is entered. The main menu is two lists, the characters and the things to do; a dialog is one, in
// reading order. A control no table names is still listed, so that an update of the game or the loader can
// hide none. Pure. docs/keyboard-play.md#menus-in-a-set-order
namespace D2RAccess::FrontMenuOrder {
struct Control {
	std::string panel, name;
	MenuCursor::Rect rect;
	bool character = false; // a row of the character list
	bool chosen = false;    // the row the game has chosen
	bool disabled = false;
};
struct Screen {
	std::vector<MenuOrder::List> lists;
	std::vector<MenuOrder::Id> ids; // of each control, by its index; one in no list is not the arrows'
	bool gamesEntrance = false;     // a dialog: entered where the game's focus or the top left is, not by the order
	bool mainMenu = false;
	MenuOrder::Id chosen = 0;       // the chosen character's row, 0 with none
	size_t characters = 0;
};

// Nothing for a screen with no order, which goes by where things are drawn. `cover`: the panel that has the
// whole menu, empty when none does.
std::optional<Screen> Read(std::string_view cover, std::span<const Control> controls);
}
