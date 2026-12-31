#pragma once

#include "native_ui.h"
#include "stash_count.h"
#include "ui_text.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>
#include <string_view>

// Where in a panel of items the highlight is, apart from the item there: what the panel is
// called, the stash's tab, page and gold, whose side of a trade, the slot or the cell. UI thread.
namespace D2RAccess::InventoryPlace {
bool IsInventory(UiText::Kind kind);
// The readout of the place with no item in it yet: its panel and section, its slot or its cell.
UiText::Readout Inventory(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeUi::Type& type);
// The panel the last Inventory was about, 0 since Leave.
uintptr_t Panel();
void Leave();
// A pop-up over the inventory: a "...Modal", or the shop's buy confirmation, which
// is a list in the NPC's dialogue panel while the shop stays open (a tester, 2026-10-25).
bool PopupOverInventory(uintptr_t panel);
// Where a carried item was just put down, so releasing it is not only "item
// released". Equipment slots, grid cells and belt cells are exact.
std::string Destination(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeUi::Type& type);

// The inventory's gold row and the stash's say the amount in place of their label: the
// readout's option then, and true. Any other focus is left alone.
bool GoldAmount(const D2RL::PluginContext* context, NativeUi::Focus focus, UiText::Readout& readout);
// The shared stash's page as its box says it; empty on any other tab or panel.
std::string SharedPage(uintptr_t panel);
// The inventory's own gold as "312 gold"; empty when it cannot be read.
std::string CarriedGold();
// Whether a control of this name shows that amount.
bool ShowsCarriedGold(std::string_view widget);
// An empty stash slot named from its widget, whose layout name is the item code, as "Chipped Amethyst: 0".
std::string EmptyStashSlot(const D2RL::PluginContext* context, uintptr_t widget);
// The stash says its tab as it opens, wherever the first focus lands, and the shared
// stash's page as RB and LB turn it (a tester, 2026-10-15).
void TickStash(const D2RL::PluginContext* context, uint64_t now, NativeUi::Focus focus);
// A shop's window is open, the only place an item is sold.
bool ShopOpen();
// See interaction_reader.h.
StashCount::GoldTab OpenStashTab(const D2RL::PluginContext* context);
void Reset();
// The stash opened and is still to be named.
bool Owes();
}
