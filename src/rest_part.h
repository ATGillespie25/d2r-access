#pragma once

#include "menu_part.h"

// Any panel that needs no more than reading order: one list of what is on it, entered where the game's focus or the
// top left is. It owns the dialogs, whose panels the game calls "...Modal"; a panel that is given to it gets a set
// order with nothing written for it. Pure. docs/menus.md
namespace D2RAccess::RestPart {
bool Owns(std::string_view panel);
MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand& hand);

inline constexpr MenuPart::Part Dialogs{.name = "reading order", .owns = Owns, .read = Read};
}
