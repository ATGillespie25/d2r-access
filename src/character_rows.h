#pragma once

#include "focus_indicator.h"
#include "widgets.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The rows of the character-select screen's list: which one is focused, who it is and what the
// buttons do there. UI thread.
namespace D2RAccess::CharacterRows {
inline constexpr const char* CharacterSelectPanelName = "CharacterSelectPanel";
// Whether the control is that list's row template, whose place in the list comes from the indicator.
bool IsCharacterRow(const FocusIndicator::Match& match);
// Index of the character list row under the indicator, or -1 when the
// matched widget is not that list's row template.
int CharacterRowIndex(const FocusIndicator::Match& match, const Widgets::Rect& indicator);
// The actual focused clone owns the current runtime text. The indexed path is
// retained for the geometry fallback, where no native row object is available.
std::string CharacterRowPhrase(const D2RL::PluginContext* context, int rowIndex, uintptr_t nativeRow);
// The name, title and level a row draws, empty when it has none to give.
std::string CharacterRowText(uintptr_t row);
// The buttons that act on a row, as the control hints say them.
std::string Legend();
}
