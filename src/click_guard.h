#pragma once

#include "menu_model.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// Whether a press on the cursor's place can go to the game yet, by press_gate.h. One that can't is answered "Not yet",
// and the player presses again once the first's outcome is told. UI thread. docs/menus.md#a-second-press
namespace D2RAccess::ClickGuard {
// True when the press is held back, which has then been said.
bool HeldBack(const D2RL::PluginContext* context, uint64_t now, const MenuModel::Entry& entry);
// A click for the cursor's place went to the mouse.
void Sent(const MenuModel::Entry& entry);
void Reset();
}
