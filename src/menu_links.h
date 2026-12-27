#pragma once

#include "menu_cursor.h"
#include "menu_model.h"

#include <span>
#include <vector>

// The steps of the arrows that are laid down for one screen of the game, where the nearest thing that way is not
// the one meant. UI thread. docs/keyboard-play.md
namespace D2RAccess::MenuLinks {
// Added to `links` after the ones made for what the arrows miss, so these come first. `targets` go by the index of `entries`.
void Add(const std::vector<MenuModel::Entry>& entries, std::span<const MenuCursor::Target> targets, std::vector<MenuCursor::Link>& links);
}
