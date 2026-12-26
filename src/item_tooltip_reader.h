#pragma once

#include "native_ground_items.h"
#include "native_tooltips.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// An item's own tooltip, in the order the screen draws it: the
// name is spoken, with its price in a shop, and the rest is held
// for the player to ask for.
// UI thread. docs/native-tooltips.md
namespace D2RAccess::ItemTooltipReader {
struct Described {
	std::string description;   // said as the item is come to
	std::string comparisonNow; // the equipped item, when it is read as it appears (CompareAloud)
	std::string compareHint;   // how to read it, when the hint is due
};
// `focusKey` owns the detail it offers and `linesOwner` the lines (on_demand_reader.h).
Described Describe(const D2RL::PluginContext* context, const NativeTooltips::Snapshot& tooltip, uintptr_t widget,
	const NativeGroundItems::UnitLabel& itemLabel, const std::string& size, const std::string& linesOwner, const std::string& focusKey);

// See interaction_reader.h.
bool CompareAloud();
void SetCompareAloud(bool enabled);
bool CompareHint();
void SetCompareHint(bool enabled);
void SetItemLogging(bool enabled);
bool ItemLogging();
void Reset();
}
