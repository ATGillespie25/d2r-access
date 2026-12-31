#pragma once

#include "menu_model.h"

#include <string>

// The keyboard cursor's own words for a place of the menu, where no reader says it. UI thread.
namespace D2RAccess::PlaceWords {
// What it is called, and that it is unavailable where the game has switched it off. Empty while it has no words.
std::string Called(const MenuModel::Entry& entry, const MenuCursor::Place& place);
// What it is, for the key that asks again: its part's words, or those last said of it, or its name.
std::string Again(const MenuModel::Entry& entry, const MenuCursor::Place& place);
}
