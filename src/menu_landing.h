#pragma once

#include "menu_model.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The game's side of the cursor coming to a place: the pointer put there and the tooltip under it, and the click that
// choosing a row or a quest takes. Whoever moved the cursor, it lands this one way. UI thread. docs/menus.md
namespace D2RAccess::MenuLanding {
// `rect`: where the pointer goes for the place. False when the pointer did not get there: a click is refused then.
// `sinceTick`: for the log, how far into the update this is.
bool Point(const D2RL::PluginContext* context, uint64_t now, const MenuModel::Entry& entry, const MenuCursor::Place& place,
	const NativeUi::Rect& rect, bool holding, double sinceTick);
// The click that landing there takes, if it takes one: what Enter acts on is the row the list has chosen.
void Choose(const D2RL::PluginContext* context, uint64_t now, const MenuModel::Entry& entry, const NativeUi::Rect& rect, bool reached);

// The last click that went to a row of a list that tells choosing from acting; widget 0 forgets it.
void NoteRowClick(uintptr_t widget, uint64_t now);
bool RowJustClicked(uintptr_t widget, uint64_t now);
}
