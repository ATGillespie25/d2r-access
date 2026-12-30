#pragma once

#include "menu_cursor.h"

#include <D2RLPlugin/api.h>

// One log line for each arrow press in a keyboard menu, so that a wrong move can be read back. UI thread.
namespace D2RAccess::MenuArrowLog {
// `from` and `to` name the controls of the menu as it was last read; either may be empty.
void Step(const D2RL::PluginContext* context, GridJump::Direction direction, const MenuCursor::Place& from,
	const MenuCursor::Place& to, const char* why);
}
