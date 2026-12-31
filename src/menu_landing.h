#pragma once

#include "menu_model.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The game's side of the cursor coming to a place: the pointer put there and the tooltip under it, a row chosen and a
// quest clicked. Whoever moved the cursor, it lands this one way. UI thread. docs/menus.md
namespace D2RAccess::MenuLanding {
// `rect`: where the pointer goes for the place. False when the pointer did not get there: a click is refused then.
// `sinceTick`: for the log, how far into the update this is.
bool Point(const D2RL::PluginContext* context, const MenuModel::Entry& entry, const MenuCursor::Place& place,
	const NativeUi::Rect& rect, bool holding, double sinceTick);
// What landing there chooses, if anything: what Enter acts on is the row the list has chosen. Never a click on a row, for
// two of them in half a second act on it, and the cursor only passes.
void Choose(const D2RL::PluginContext* context, const MenuModel::Entry& entry, const NativeUi::Rect& rect);
}
