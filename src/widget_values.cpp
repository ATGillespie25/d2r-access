#include "widget_values.h"

#include "async_log.h"
#include "control_phrase.h"
#include "focus_indicator.h"
#include "localization.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "speech_strings.h"
#include "ui_text.h"
#include "widgets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace D2RAccess::WidgetValues {
namespace {
// Value controls declare no children in their layout, but the engine creates
// some at runtime. Measured 2026-09-14: a SettingsSliderWidget owns a child
// "Indicator" (the handle) whose x runs from the slider's left edge (0%) to
// slider.width - indicator.width (100%): Music at 187/417 = 45%, the advanced
// volumes at 417/417 = 100%. Toggles exposed no child.
constexpr const char* SliderIndicatorChild = "Indicator";

constexpr const char* CarouselWidgetType  = "CarouselWidget";

std::vector<Widgets::Step> Steps(const Generated::WidgetEntry& widget) {
	std::vector<Widgets::Step> steps;
	steps.reserve(widget.pathLength + 1);
	for (uint32_t i = 0; i < widget.pathLength; ++i) {
		steps.push_back({ widget.path[i].name, widget.path[i].anchorX, widget.path[i].anchorY });
	}
	return steps;
}

std::string PercentText(int percent) {
	char text[16] {};
	std::snprintf(text, sizeof(text), "%d%%", percent);
	return text;
}
}

std::optional<int> SliderPercent(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget) {
	if (std::strcmp(widget.type, SliderWidgetType) != 0) {
		return std::nullopt;
	}
	const Widgets::Step        root { nullptr, catalog.rootAnchorX, catalog.rootAnchorY };
	std::vector<Widgets::Step> steps = Steps(widget);
	const auto                 track = Widgets::AbsoluteRect(catalog.panel, root, steps);
	steps.push_back({ SliderIndicatorChild, 0.0f, 0.0f });
	const auto handle = Widgets::AbsoluteRect(catalog.panel, root, steps);
	if (!track || !handle) {
		return std::nullopt;
	}
	const int32_t range = track->width - handle->width;
	if (range <= 0) {
		return std::nullopt;
	}
	const int32_t offset  = std::clamp(handle->x - track->x, 0, range);
	const double  percent = 100.0 * static_cast<double>(offset) / static_cast<double>(range);
	return static_cast<int>(percent + 0.5);
}

std::string SliderText(int percent, uintptr_t widget) {
	const std::string shown = NativeValueControls::Shown(widget);
	return shown.empty() || shown == std::to_string(percent) ? PercentText(percent) : shown;
}

std::string ValueText(const Generated::WidgetEntry& widget, std::string_view raw) {
	const bool numeric = !raw.empty() && std::all_of(raw.begin(), raw.end(), [](char c) { return c >= '0' && c <= '9'; });
	if (widget.states != nullptr && numeric) {
		const unsigned long index = std::strtoul(std::string(raw).c_str(), nullptr, 10);
		if (index < widget.stateCount) {
			const std::string localized = Localization::Text(widget.states[index]);
			return localized.empty() ? std::string(widget.states[index]) : localized;
		}
	}
	const std::string localized = Localization::Text(raw);
	return localized.empty() ? ControlPhrase::Spoken(std::string(raw)) : localized;
}

std::string SdkState(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget) {
	const std::vector<Widgets::Step> steps = Steps(widget);
	if (std::strcmp(widget.type, ToggleWidgetType) == 0) {
		const auto toggled = Widgets::Toggled(catalog.panel, steps);
		return !toggled ? std::string{} : *toggled ? Strings::Current().checked : Strings::Current().unchecked;
	}
	if (std::strcmp(widget.type, DropdownWidgetType) == 0 && widget.states != nullptr) {
		// A list built at runtime declares "?", and its index names nothing here.
		const auto index = Widgets::DropdownSelection(catalog.panel, steps);
		if (index && *index < widget.stateCount && std::strcmp(widget.states[*index], "?") != 0)
			return ValueText(widget, std::to_string(*index));
	}
	return {};
}

uintptr_t LiveWidget(uintptr_t nativeWidget) {
	return nativeWidget != 0 ? nativeWidget : NativeUi::CurrentFocus().widget;
}

std::string NativeState(const Generated::WidgetEntry& widget, uintptr_t live) {
	if (live == 0) return {};
	const NativeMemory::ReadScope scope;
	// A message can name a control other than the focused one: never read a neighbour's value.
	if (NativeWidgets::ReadName(live) != widget.name) return {};
	if (std::strcmp(widget.type, DropdownWidgetType) == 0) return ControlPhrase::Spoken(UiText::Clean(NativeUi::DropdownText(live)));
	if (std::strcmp(widget.type, ToggleWidgetType) == 0) {
		const auto toggled = NativeUi::Toggled(live);
		return !toggled ? std::string{} : *toggled ? Strings::Current().checked : Strings::Current().unchecked;
	}
	if (std::strcmp(widget.type, CarouselWidgetType) == 0) return NativeValueControls::Shown(live);
	return {};
}
}
