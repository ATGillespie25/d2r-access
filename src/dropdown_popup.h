#pragma once

#include "generated/panel_widgets.h"
#include "widgets.h"

#include <D2RLPlugin/api.h>

#include <optional>
#include <string>

// The list a dropdown opens, and which of its options is highlighted.
// A dropdown opens a popup panel whose rows are clones of one template, all
// with the same name (DropdownListContentsHD.json). The highlighted option is
// the row the game focuses; without one, the row under the focus indicator,
// whose index is its distance from the first row in row heights.
// UI thread.
namespace D2RAccess::DropdownPopup {
// The popup is the panel in front, and holds the focus.
bool Active();
// Says the popup row the game focuses, which needs no geometry. False when no popup is in front or the game's
// focus is no row with words.
bool TickFocused(const D2RL::PluginContext* context);
// Reads the row under the indicator. False when no popup is in front.
bool Tick(const D2RL::PluginContext* context, const Widgets::Rect& indicator);
// Something else has the focus: the next popup is a fresh one.
void Left();
// The dropdown read last, whose popup opens next.
void SetOwner(const Generated::PanelWidgets* panel, const Generated::WidgetEntry* widget, const std::string& id);
// The option last highlighted in the popup of the dropdown `id`.
std::optional<int> Picked(const std::string& id);
// See focus_tracker.h.
void NoteScrollInput();
void Reset();

inline constexpr const char* PopupSlotFormat = "ListItem%d";
}
