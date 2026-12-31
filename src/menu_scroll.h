#pragma once

#include "menu_cursor.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// A row of a list that lies out of view, brought in by the mouse wheel before the cursor lands on it. UI thread.
// docs/menus.md
namespace D2RAccess::MenuScroll {
// The row is wanted in view; one already on its way goes on.
void Bring(const MenuCursor::Place& row);
void Forget();
// The row on its way, widget 0 with none.
const MenuCursor::Place& Row();
// Once in each update after a turn of the wheel, with the menu just read again: the next turn, as soon as the list has
// moved or shown that it won't. True when the row is in view, to be landed on; a row that will not come is given up, and
// said to be unavailable. `from`: where the key was pressed.
bool Turned(const D2RL::PluginContext* context, uint64_t now, const MenuCursor::Place& from);
}
