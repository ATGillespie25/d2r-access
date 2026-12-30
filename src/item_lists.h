#pragma once

#include "menu_part.h"

#include <string>
#include <string_view>

// The bag, the stash, what is worn and the belt as lists of a menu. With an empty hand each is a list of what is in it,
// one stop an item whatever its size; with an item in hand the two grids are walked by cell (menu_cells.h). Pure:
// item_part.cpp puts it in the menu's table. docs/menus.md, what is said docs/speech-design.md
namespace D2RAccess::ItemLists {
// What the lists are named by that no control says.
struct Facts {
	bool secondWeaponSet = false;
	std::string cube; // what the cube is called
};

bool Owns(std::string_view panel);
MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand& hand, const Facts& facts);
// "Empty" for a list with nothing in it; every other stop is named by the readers.
std::string Line(const MenuPart::At& at);
// Of an item in a grid: its row, column and size.
std::string Where(const MenuPart::At& at);
// Of a cell with an item in hand: what it would lie on.
std::string Cell(MenuPart::Controls controls, const MenuPart::List& list, GridJump::Cell cell, const MenuPart::Hand& hand);
std::string Room(MenuPart::Controls controls, const MenuPart::List& list);
// The largest free rectangle and the free cells: "Room for 2 by 4. Free: 12"
std::string RoomWords(const GridJump::Grid& grid);
}
