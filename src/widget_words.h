#pragma once

#include "generated/panel_widgets.h"

#include <cstdint>
#include <string>
#include <string_view>

// What a control of the generated catalogue is called and what kind it is: the game's own strings
// by the layout's keys, the mod's words where there are none. UI thread.
namespace D2RAccess::WidgetWords {
// Own text, else the row label next to it, else a literal, else the tooltip
// (icon-only buttons such as DeleteCharacter carry nothing else), else the name.
std::string Label(const Generated::WidgetEntry& widget, uintptr_t nativeWidget = 0, std::string_view panel = {});
// nullptr for a type spoken by its label alone.
const char* Role(const Generated::WidgetEntry& widget);
std::string TextForKey(const char* key);
// A string the game fills in as it shows it (CharacterGameVersionTooltip: 'Create a "%s" version of
// your character.'): the widget's own copy when the game formatted it, else the placeholder filled
// with the choice of the dropdown beside it (a tester, 2026-11-02, heard the "%s").
std::string Formatted(std::string text, uintptr_t nativeWidget);
// Every options screen the catalog carries: Gameplay, Video, Sound, Online
// Game, Loot Filter, Character. No other panel name contains the word.
bool IsOptionsPanel(const char* panel);
}
