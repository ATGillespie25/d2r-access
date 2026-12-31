#include "character_rows.h"

#include "character_saves.h"
#include "dropdown_popup.h"
#include "localization.h"
#include "native_widgets.h"
#include "speech_strings.h"
#include "widget_words.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

namespace D2RAccess::CharacterRows {
namespace {
using DropdownPopup::PopupSlotFormat;
using FocusIndicator::Match;
using FocusIndicator::WidgetRect;
using WidgetWords::TextForKey;

// Character list rows are the same kind of slots, with "Name" and
// "Level&Class" text boxes ("yarkey", "Bárbaro de niv. 1").
constexpr const char* CharacterListWidget    = "CharacterList";
constexpr const char* CharacterRowName       = "Name";
constexpr const char* CharacterRowDetail     = "Level&Class";
// Above the name once a difficulty is beaten ("Slayer"; a tester, 2026-10-30).
constexpr const char* CharacterRowTitle      = "Title";

// CharacterSelectPanelHD.json: the character list's rows are clones of one
// ListItemWidget template whose texts are set at runtime. Native focus supplies
// the actual clone; geometry and save order are the fallback.
constexpr const char* CharacterRowWidget       = "CharacterTemplate";
// The controller legend under the list (filled at runtime, unreadable) shows
// play on the A face button and delete on X (observed on an Xbox pad,
// 2026-09-15); the layout's QuickPlayButton text and DeleteCharacter tooltip
// name the actions.
struct LegendAction {
	const char* button;
	const char* textKey;
};
constexpr LegendAction CharacterRowActions[] = {
	{ "A", "PlayTab" },
	{ "X", "strDelete" },
};

// "Slayer TankMan", or the title alone when it already holds the name.
std::string Titled(std::string name, const std::string& title) {
	if (title.empty()) return name;
	if (title.find(name) != std::string::npos) return title;
	return title + " " + name;
}

}

std::string CharacterRowText(uintptr_t row) {
	if (row == 0) return {};
	std::string name = NativeWidgets::ReadText(NativeWidgets::FindChild(row, CharacterRowName));
	if (name.empty()) return {};
	name = Titled(std::move(name), NativeWidgets::ReadText(NativeWidgets::FindChild(row, CharacterRowTitle)));
	if (const std::string detail = NativeWidgets::ReadText(NativeWidgets::FindChild(row, CharacterRowDetail)); !detail.empty()) {
		name += ", " + detail;
	}
	return name;
}

bool IsCharacterRow(const Match& match) {
	return std::strcmp(match.panel->panel, CharacterSelectPanelName) == 0 && std::strcmp(match.widget->name, CharacterRowWidget) == 0;
}

int CharacterRowIndex(const Match& match, const Widgets::Rect& indicator) {
	if (!IsCharacterRow(match)) {
		return -1;
	}
	const auto row = WidgetRect(*match.panel, *match.widget);
	if (!row || row->height <= 0) {
		return -1;
	}
	return std::max(0, static_cast<int>(std::lround(static_cast<double>(indicator.y - row->y) / static_cast<double>(row->height))));
}

std::string CharacterRowPhrase(const D2RL::PluginContext* context, int rowIndex, uintptr_t nativeRow) {
	if (std::string text = CharacterRowText(nativeRow); !text.empty()) return text;
	// The row has no words of its own to give: which one it is comes from the indicator.
	FocusIndicator::Answered(context, CharacterSelectPanelName, CharacterRowWidget);
	char slot[32] {};
	std::snprintf(slot, sizeof(slot), PopupSlotFormat, rowIndex);
	const std::string namePath[]   = { CharacterListWidget, slot, CharacterRowName };
	const std::string detailPath[] = { CharacterListWidget, slot, CharacterRowDetail };
	const std::string titlePath[]  = { CharacterListWidget, slot, CharacterRowTitle };
	if (std::string name = NativeWidgets::TextAt(CharacterSelectPanelName, namePath); !name.empty()) {
		name = Titled(std::move(name), NativeWidgets::TextAt(CharacterSelectPanelName, titlePath));
		if (const std::string detail = NativeWidgets::TextAt(CharacterSelectPanelName, detailPath); !detail.empty()) {
			name += ", " + detail;
		}
		return name;
	}
	const std::vector<CharacterSaves::Character> characters = CharacterSaves::Load(context);
	if (rowIndex >= static_cast<int>(characters.size())) {
		char text[64] {};
		std::snprintf(text, sizeof(text), Strings::Current().optionIndex, rowIndex + 1);
		return text;
	}
	const CharacterSaves::Character& character = characters[static_cast<size_t>(rowIndex)];
	std::string                      phrase    = character.name;
	if (const char* classKey = CharacterSaves::ClassKey(character.classIndex); classKey != nullptr) {
		const std::string className = Localization::Text(classKey);
		phrase += ", ";
		phrase += className.empty() ? classKey : className;
	}
	char level[32] {};
	std::snprintf(level, sizeof(level), Strings::Current().characterLevel, character.level);
	phrase += ", ";
	phrase += level;
	return phrase;
}

std::string Legend() {
	std::string legend;
	for (const LegendAction& action : CharacterRowActions) {
		if (const std::string text = TextForKey(action.textKey); !text.empty()) {
			legend += legend.empty() ? "" : ", ";
			legend += std::string(action.button) + ": " + text;
		}
	}
	return legend;
}
}
