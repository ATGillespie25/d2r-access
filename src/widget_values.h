#pragma once

#include "generated/panel_widgets.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// What a value control of the generated catalogue is set to: a slider by its handle or its
// number, the others by their native widget. UI thread. docs/native-ui.md
namespace D2RAccess::WidgetValues {
inline constexpr const char* SliderWidgetType     = "SettingsSliderWidget";
inline constexpr const char* DropdownWidgetType  = "DropdownListWidget";
inline constexpr const char* ToggleWidgetType    = "ToggleButtonWidget";

// 0-100 from the handle position, or nothing when the control is not a slider
// or its handle cannot be resolved.
std::optional<int> SliderPercent(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget);
// The handle's place on the track is a percentage only on a slider from 0 to 100; on any other the
// number the game shows is the value (the resolution scale at 100 had its handle a third of the way).
std::string SliderText(int percent, uintptr_t widget);
// A dropdown/carousel value arrives as an index into its layout `states`; a
// slider or free value arrives as text. Either is localized when it is a key.
std::string ValueText(const Generated::WidgetEntry& widget, std::string_view raw);
// The focused widget itself: the resolved one, else the game's focus.
uintptr_t LiveWidget(uintptr_t nativeWidget);
// The state a value control shows, read from the widget; each reader checks the widget's class,
// so a mismatch or a changed build gives "" and SdkState is asked instead (docs/native-ui.md).
std::string NativeState(const Generated::WidgetEntry& widget, uintptr_t live);
// The same from the loader, by the control's name path, for a checkbox or a dropdown with fixed options; ""
// otherwise, and Settings.json answers last.
std::string SdkState(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget);
}
