#include "widget_words.h"

#include "generated/panel_titles.h"
#include "localization.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace D2RAccess::WidgetWords {
namespace {
// A tab bar carries no label of its own in the layouts. What the player is
// standing on when focus lands there is a tab, so its text is the name --
// read live, the same way TabReader reads it.
constexpr const char* TabBarWidgetType    = "TabBarWidget";
constexpr const char* ButtonWidgetType    = "ButtonWidget";
// The Orifice in Tal Rasha's Chamber is the Imbue panel retitled; its button puts the staff in.
constexpr const char* OrificeTitleKey     = "OrificePanelTitle";
// Scroll plumbing: its layout name is not something to say aloud.
constexpr const char* InternalWidgetTypes[] = { "ScrollControllerWidget", "ScrollViewWidget", "ScrollSpeechWidget", "ScrollingSpeechWidget" };

// Widget type (from the layout JSON) -> spoken control role. Types not listed
// are spoken by label alone.
struct RoleMapping {
	const char* type;
	const char* Strings::Table::*role;
};
constexpr RoleMapping RoleMappings[] = {
	{ "ButtonWidget", &Strings::Table::roleButton },
	{ "ToggleButtonWidget", &Strings::Table::roleCheckbox },
	{ "DropdownListWidget", &Strings::Table::roleDropdown },
	{ "CarouselWidget", &Strings::Table::roleDropdown },
	{ "SettingsSliderWidget", &Strings::Table::roleSlider },
	{ "SliderWidget", &Strings::Table::roleSlider },
	{ "InputTextBoxWidget", &Strings::Table::roleTextField },
	{ "TabBarWidget", &Strings::Table::roleTabs },
	{ "FocusableListContainerWidget", &Strings::Table::roleList },
};

// A list the game names only internally, and the mod's word for it: the Chronicle's categories
// (ChronicleBaseListPanelHD.json, TabScrollViewContainer). No game string says "Categories".
struct ModLabel {
	const char* widget;
	const char* Strings::Table::* text;
};
constexpr ModLabel ModLabels[] = {
	{ "TabScrollViewContainer", &Strings::Table::categories },
};

constexpr std::string_view Placeholder = "%s";

bool IsInternalWidget(const Generated::WidgetEntry& widget) {
	return std::any_of(std::begin(InternalWidgetTypes), std::end(InternalWidgetTypes), [&](const char* type) { return std::strcmp(widget.type, type) == 0; });
}

// A widget labelled with its panel's layout title says the title the game gave the panel
// instead (PanelState::Titled); the Orifice's button says what it does. "" for any other.
std::string Retitled(std::string_view panel, const Generated::WidgetEntry& widget) {
	const std::string title = panel.empty() ? std::string {} : PanelState::TitleOf(panel);
	if (title.empty()) return {};
	const auto layout = std::ranges::find_if(Generated::PanelTitles, [&](const auto& entry) { return panel == entry.panel; });
	if (layout == std::end(Generated::PanelTitles)) return {};
	const auto keyed = [&](const char* key) { return key != nullptr && std::strcmp(key, layout->stringKey) == 0; };
	if (!keyed(widget.textKey) && !keyed(widget.labelKey)) return {};
	if (std::strcmp(widget.type, ButtonWidgetType) == 0 && title == UiText::Clean(Localization::Text(OrificeTitleKey))) {
		return Strings::Current().orificeInsert;
	}
	return title;
}
}

bool IsOptionsPanel(const char* panel) {
	return panel != nullptr && std::string_view(panel).find("Options") != std::string_view::npos;
}

std::string TextForKey(const char* key) {
	return key != nullptr ? Localization::Text(key) : std::string {};
}

std::string Formatted(std::string text, uintptr_t nativeWidget) {
	const size_t at = text.find(Placeholder);
	if (at == std::string::npos || nativeWidget == 0) return text;
	const NativeMemory::ReadScope scope;
	if (const std::string own = UiText::Clean(NativeWidgets::ReadText(nativeWidget)); !own.empty() && own.find(Placeholder) == std::string::npos) return own;
	for (const uintptr_t sibling : NativeUi::Children(NativeUi::Parent(nativeWidget))) {
		if (const std::string choice = UiText::Clean(NativeUi::DropdownText(sibling)); !choice.empty()) return text.replace(at, Placeholder.size(), choice);
	}
	return text;
}

std::string Label(const Generated::WidgetEntry& widget, uintptr_t nativeWidget, std::string_view panel) {
	if (std::string retitled = Retitled(panel, widget); !retitled.empty()) return retitled;
	std::string text = TextForKey(widget.textKey);
	if (text.empty()) {
		text = TextForKey(widget.labelKey);
	}
	if (text.empty() && widget.text != nullptr && widget.text[0] != '\0') {
		text = widget.text;
	}
	// A button whose words the game sets as its dialog opens has none in the layout: YES and NO were "Confirm" and
	// "Dismiss" (2026-12-27, and again 2026-12-29 while the button's tooltip was read for its words).
	if (text.empty() && nativeWidget != 0 && std::strcmp(widget.type, ButtonWidgetType) == 0) {
		const NativeMemory::ReadScope scope;
		text = UiText::Clean(NativeUi::ButtonCaption(nativeWidget));
	}
	if (text.empty()) {
		text = Formatted(TextForKey(widget.tooltipKey), nativeWidget);
	}
	// The tab strips the game gives no label to -- the menu switcher across the
	// top above all, but also the lobby's and the settings' -- would otherwise
	// announce their internal name ("UISwitcherTabs, tabs", measured
	// 2026-09-19). A strip that does carry a label keeps it.
	if (text.empty() && nativeWidget != 0 && std::strcmp(widget.type, TabBarWidgetType) == 0) {
		text = UiText::Clean(NativeUi::SelectedTabText(nativeWidget));
	}
	for (const ModLabel& mod : ModLabels) {
		if (text.empty() && std::strcmp(widget.name, mod.widget) == 0) text = Strings::Current().*mod.text;
	}
	if (text.empty() && !IsInternalWidget(widget)) {
		text = widget.name;
	}
	return text;
}

const char* Role(const Generated::WidgetEntry& widget) {
	for (const RoleMapping& mapping : RoleMappings) {
		if (std::strcmp(widget.type, mapping.type) == 0) {
			return Strings::Current().*mapping.role;
		}
	}
	return nullptr;
}
}
