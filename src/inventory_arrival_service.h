#pragma once

#include <cstdint>

namespace D2RL { struct PluginContext; }

// Says where a bought or taken-off item landed while the inventory is open, and that one was sold or dropped.
// docs/inventory-npc-followup.md#arrivals and #sold-and-dropped
namespace D2RAccess::InventoryArrivalService {
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context);
void Unregister();
// The player pressed the key that sells, moves or drops this item, so it gets an outcome. Nothing for an item not theirs.
void Asked(const D2RL::PluginContext* context, uint32_t id);
// "<item> moved to the personal stash" for an item sent there straight from the backpack.
bool StashNotice();
void SetStashNotice(bool on);
}
