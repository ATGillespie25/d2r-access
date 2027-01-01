#pragma once

#include <cstdint>

namespace D2RL { struct PluginContext; }

// Says where a bought or taken-off item landed while the inventory is open, and that one was sold or dropped.
// docs/inventory.md#arrivals and #sold-and-dropped
namespace D2RAccess::InventoryArrivalService {
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context);
void Unregister();
// The player pressed the key that sells, moves, drops or puts on this item, so it gets an outcome. Nothing for an item
// not theirs. `equipOnly`: the Shift key, which answers only for what is carried or worn.
void Asked(const D2RL::PluginContext* context, uint32_t id, bool equipOnly = false);
// The player pressed the key that uses it: the right click. `shift`: for the mercenary.
void Used(const D2RL::PluginContext* context, uint32_t id, bool shift);
// The last key pressed is still to be answered for an item. What the cursor lands on by itself is read after that.
bool Owes();
// Something asked of an item is still to be answered, whatever has been pressed since.
bool Asking();
// A press was answered "Not yet" and did nothing: the first one still leads, and its outcome doesn't cut that off.
void KeptBack();
// A key whose outcome another service tells (belt_fill.h) is to lead as an item's does.
void KeyAnswering();
// Gold the player moved with the stash open: into which one, ahead of what is left.
void TellGold(const D2RL::PluginContext* context);
// "<item> moved to the personal stash" for an item sent there straight from the backpack.
bool StashNotice();
void SetStashNotice(bool on);
// An item the player asked something of is still being watched.
bool Waits();
}
