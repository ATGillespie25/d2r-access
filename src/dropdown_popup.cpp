#include "dropdown_popup.h"

#include "async_log.h"
#include "display_modes.h"
#include "focus_indicator.h"
#include "input_direction.h"
#include "localization.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "place_here.h"
#include "popup_scroll.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>

namespace D2RAccess::DropdownPopup {
namespace {
using FocusIndicator::Catalog;
using FocusIndicator::WidgetRect;

constexpr const char* DropdownPopupPanel  = "DropdownListContents";
// A dropdown whose options are built at runtime declares this placeholder.
constexpr const char* DynamicStatesMarker = "?";
// The one runtime list we can rebuild: the display's modes (VideoOptionsPanel).
constexpr const char* ScreenResolutionWidget = "ScreenResolution";
// DropdownListContentsHD.json: rows live in ListWidget "Items", scrolled by
// ScrollControllerWidget "ScrollController". Measured 2026-09-15: the game
// clones ItemTemplate into 13 children of Items named "ListItem0".."ListItem12"
// (one per VISIBLE slot, recycled as the list scrolls), so no rect reveals
// which option a slot shows: the slot's own text is read from its native
// "TextBox" child (native_widgets.h). The press-tracked scroll below only
// keeps the option index for the dropdown's value when the text cannot be
// read: one press that left the indicator on the same row scrolled the list
// by one. It must follow within one update.
constexpr unsigned    PopupDirectionMaxAgeMs = 400;
constexpr const char* PopupSlotItems         = "Items";
constexpr const char* PopupSlotTextBox       = "TextBox";
constexpr const char* DropdownPopupItem   = "ItemTemplate";

struct DropdownSession {
	const Generated::PanelWidgets* panel      = nullptr;
	const Generated::WidgetEntry*  widget     = nullptr;
	std::string                    id;
	std::optional<int>             popupIndex;   // last option highlighted in the popup
	PopupScroll::Tracker           scroll;
};
DropdownSession g_dropdown;
bool            g_popupWasActive = false;

int                          g_scrollInputs = 0;     // ManualScrollInput messages since the last popup read

// Row highlighted in a dropdown popup: spoken as the owning dropdown's state
// name when its options are static, else as "option N of M".
bool HasStaticStates(const Generated::WidgetEntry* widget) {
	return widget != nullptr && widget->states != nullptr && widget->stateCount > 0 && std::strcmp(widget->states[0], DynamicStatesMarker) != 0;
}

// Number of options in the open dropdown's popup, when known.
std::optional<int> PopupOptionCount() {
	if (HasStaticStates(g_dropdown.widget)) {
		return static_cast<int>(g_dropdown.widget->stateCount);
	}
	if (g_dropdown.widget != nullptr && std::strcmp(g_dropdown.widget->name, ScreenResolutionWidget) == 0) {
		return static_cast<int>(DisplayModes::Modes().size());
	}
	return std::nullopt;
}

int PopupTrackedOption(int visibleRow) {
	const auto count     = PopupOptionCount();
	const auto direction = InputDirection::LastVertical(PopupDirectionMaxAgeMs);
	const int  inputs    = g_scrollInputs;
	g_scrollInputs       = 0;
	return g_dropdown.scroll.Option(visibleRow, count, direction, inputs);
}

// A popup row's text, spoken as "W by H" when it is a resolution.
std::string SpokenRowText(const std::string& text) {
	unsigned          width = 0, height = 0;
	char              trailing = '\0';
	if (sscanf_s(text.c_str(), "%ux%u%c", &width, &height, &trailing, 1) == 2) {
		char spoken[64] {};
		std::snprintf(spoken, sizeof(spoken), Strings::Current().resolution, width, height);
		return spoken;
	}
	return text;
}

// Displayed text of the popup slot `visibleRow`; "" when native access is unavailable.
std::string PopupSlotText(int visibleRow) {
	char slot[32] {};
	std::snprintf(slot, sizeof(slot), PopupSlotFormat, visibleRow);
	const std::string path[] = { PopupSlotItems, slot, PopupSlotTextBox };
	return SpokenRowText(NativeWidgets::TextAt(DropdownPopupPanel, path));
}

// The row the game focuses in the popup and its text; empty when it is not a popup row. Exact
// whatever the list's scroll, which the row-and-scroll count below only estimates.
struct FocusedRow { uintptr_t widget = 0; std::string text; };
FocusedRow PopupFocusedRow() {
	const NativeMemory::ReadScope scope;
	const uintptr_t row = NativeUi::CurrentFocus().widget;
	if (row == 0 || !NativeWidgets::ReadName(row).starts_with("ListItem")) return {};
	return { row, SpokenRowText(UiText::Clean(NativeWidgets::ReadText(NativeWidgets::FindChild(row, PopupSlotTextBox)))) };
}
FocusedRow g_popupRow; // the last row said

// The popup captures focus while open: the highlighted row is the indicator's
// distance from the first row (all rows share the template's name and size).
void AnnouncePopupRow(const D2RL::PluginContext* context, const Generated::PanelWidgets& popup, const Widgets::Rect& indicator) {
	const Generated::WidgetEntry* rowTemplate = nullptr;
	for (uint32_t i = 0; i < popup.count; ++i) {
		if (std::strcmp(popup.widgets[i].name, DropdownPopupItem) == 0) {
			rowTemplate = &popup.widgets[i];
		}
	}
	if (rowTemplate == nullptr) {
		return;
	}
	const auto row = WidgetRect(popup, *rowTemplate);
	if (!row || row->height <= 0) {
		return;
	}
	const int visibleRow = static_cast<int>(std::lround(static_cast<double>(indicator.y - row->y) / static_cast<double>(row->height)));
	if (visibleRow < 0) {
		return;
	}
	const int index = PopupTrackedOption(visibleRow);
	// The focused row said once per row and text: the game reports scroll inputs that move
	// nothing, so the counted index alone repeated a row (the user, DLSS, 2026-11-01).
	if (FocusedRow focused = PopupFocusedRow(); !focused.text.empty()) {
		g_dropdown.popupIndex = index;
		if (focused.widget == g_popupRow.widget && focused.text == g_popupRow.text) return;
		g_popupRow = std::move(focused);
		D2RAccess::AsyncLog::InfoF(context, "[focus] popup row -> \"%s\" (counted option %d)", g_popupRow.text.c_str(), index);
		// The keyboard's cursor names a row as it comes to it.
		if (const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Focus, PlaceSpeech::PlaceOf({0, g_popupRow.widget}), g_popupRow.text, true);
			!line.text.empty()) ScreenReader::Speak(line.text, line.interrupt);
		return;
	}
	if (g_dropdown.popupIndex && *g_dropdown.popupIndex == index) {
		return;
	}
	g_dropdown.popupIndex = index;

	std::string phrase = PopupSlotText(visibleRow);
	if (!phrase.empty()) {
		// The game's own text for the slot: exact whatever the scroll.
	} else if (HasStaticStates(g_dropdown.widget) && index < static_cast<int>(g_dropdown.widget->stateCount)) {
		phrase = Localization::Text(g_dropdown.widget->states[index]);
		if (phrase.empty()) {
			phrase = g_dropdown.widget->states[index];
		}
	} else {
		char text[64] {};
		const auto& modes = DisplayModes::Modes();
		if (g_dropdown.widget != nullptr && std::strcmp(g_dropdown.widget->name, ScreenResolutionWidget) == 0 && index < static_cast<int>(modes.size())) {
			std::snprintf(text, sizeof(text), Strings::Current().resolution, modes[static_cast<size_t>(index)].width, modes[static_cast<size_t>(index)].height);
		} else {
			// Other runtime lists have no known content or count.
			std::snprintf(text, sizeof(text), Strings::Current().optionIndex, index + 1);
		}
		phrase = text;
	}
	D2RAccess::AsyncLog::InfoF(context, "[focus] popup option %d (row %d + scroll %d) -> \"%s\"", index, visibleRow, g_dropdown.scroll.scrollOffset, phrase.c_str());
	ScreenReader::Speak(phrase, true);
}

}

bool Active() { return PanelState::Active() == DropdownPopupPanel; }

bool Tick(const D2RL::PluginContext* context, const Widgets::Rect& indicator) {
	const bool popupActive = Active();
	if (popupActive && !g_popupWasActive) {
		g_dropdown.popupIndex.reset(); // a fresh popup starts unscrolled
		g_dropdown.scroll = {};
	}
	g_popupWasActive = popupActive;
	if (popupActive) {
		if (const Generated::PanelWidgets* popup = Catalog(DropdownPopupPanel); popup != nullptr) {
			AnnouncePopupRow(context, *popup, indicator);
		}
	}
	return popupActive;
}

void Left() { g_popupWasActive = false; }

void SetOwner(const Generated::PanelWidgets* panel, const Generated::WidgetEntry* widget, const std::string& id) {
	g_dropdown = { panel, widget, id };
}

std::optional<int> Picked(const std::string& id) { return g_dropdown.id == id ? g_dropdown.popupIndex : std::nullopt; }
void NoteScrollInput() { ++g_scrollInputs; }
void Reset() { g_scrollInputs = 0; }
}
