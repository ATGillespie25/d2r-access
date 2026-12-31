#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// What Alt+S did: the game sorts without a word. "Sorted." and the room left, once the items lie where it put them.
// UI thread.
namespace D2RAccess::SortReport {
// The game sorted this grid. Call before the menu is read again.
void Asked(uintptr_t grid, uint64_t now);
// After each read of the menu, before the cursor lands, so that the news goes ahead of the item under it.
void Tick(const D2RL::PluginContext* context, uint64_t now);
void Forget();
// "Sorted." is still to be said.
bool Owes();
}
