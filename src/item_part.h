#pragma once

#include "item_lists.h"
#include "menu_part.h"

// The part for the inventory, the stash, what is worn and the belt: item_lists.h with the two things the game is asked.
namespace D2RAccess::ItemPart {
MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand& hand);

inline constexpr MenuPart::Part Items{.name = "items", .owns = ItemLists::Owns, .read = Read, .line = ItemLists::Line,
	.where = ItemLists::Where, .cell = ItemLists::Cell, .room = ItemLists::Room};
}
