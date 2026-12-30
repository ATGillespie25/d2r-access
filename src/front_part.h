#pragma once

#include "menu_part.h"

// The screens before a game. The main menu is two lists, the characters and the things to do; the difficulties are
// one. A control no table names is still listed, so that an update of the game or the loader can hide none. Pure.
// docs/keyboard-play.md#menus-in-a-set-order
namespace D2RAccess::FrontPart {
bool OwnsMainMenu(std::string_view panel);
MenuPart::Layout ReadMainMenu(MenuPart::Controls controls, const MenuPart::Hand& hand);
bool OwnsDifficulty(std::string_view panel);
MenuPart::Layout ReadDifficulty(MenuPart::Controls controls, const MenuPart::Hand& hand);

inline constexpr MenuPart::Part MainMenu{.name = "main menu", .owns = OwnsMainMenu, .read = ReadMainMenu};
inline constexpr MenuPart::Part Difficulty{.name = "difficulty", .owns = OwnsDifficulty, .read = ReadDifficulty};
}
