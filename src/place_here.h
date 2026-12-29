#pragma once

#include "native_ui.h"
#include "place_speech.h"

// The place a focus is on, as PlaceSpeech keeps it. Only a control with several places has a cell: what stands where a
// grid keeps its own is not the same from one look to the next in another control. UI thread.
namespace D2RAccess::PlaceSpeech {
inline Place PlaceOf(NativeUi::Focus focus) {
	if (!focus.widget) return {};
	const auto type = NativeUi::Classify(focus.widget);
	const bool cells = type.kind == UiText::Kind::InventoryGrid || type.kind == UiText::Kind::Tabs || type.name == "BeltWidget";
	return {focus.panel, focus.widget, cells ? NativeUi::FocusSelection(focus.widget) : 0};
}
inline Place Here() { return PlaceOf(NativeUi::CurrentFocus()); }
}
