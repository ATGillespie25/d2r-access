#pragma once

#include "ui_text.h"

#include <string>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// The words of a whole panel in one phrase, from its live tree, for a panel nothing of which has the focus.
namespace D2RAccess::PanelText {
struct Read {
	std::string phrase;  // its texts and its buttons, in the order they are drawn
	std::string legends; // what its button legends say: a control hint, held apart
	bool text = false;   // whether any of the phrase is a text rather than a button
};
// `buttons`: whether its buttons are read with it.
Read Whole(const D2RL::PluginContext* context, std::string_view panel, const UiText::Snapshot& snapshot, bool buttons);

// A panel's layout name in words, "TitleScreenPanel" as "Title Screen".
std::string Words(std::string_view panel);

void Append(std::string& phrase, const std::string& part);
}
