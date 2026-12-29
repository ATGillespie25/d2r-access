#pragma once

#include "speech_strings.h"

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

// How a control is said, whichever reader found it: name, role, value, states, and after a full stop what explains it.
// Pure. docs/speech-design.md 10.7
namespace D2RAccess::ControlPhrase {
struct Control {
	std::string name;
	std::string role;                // empty where the kind goes without saying: a conversation's choice, a waypoint
	std::string value;               // what a value control is set to, or the words drawn on it beside its name
	std::vector<std::string> states; // "checked", "undiscovered": every one that is not empty
	bool enabled = true;
	std::string detail;
};

inline std::string Say(const Control& control) {
	std::string phrase = control.name;
	const auto add = [&](std::string_view part, std::string_view join) {
		if (part.empty()) return;
		// A tooltip that stands in for a name ends in a full stop of its own.
		if (!phrase.empty()) phrase += phrase.ends_with('.') ? " " : join;
		phrase += part;
	};
	add(control.role, ", ");
	add(control.value, ", ");
	for (const std::string& state : control.states) add(state, ", ");
	if (!control.enabled) add(Strings::Current().unavailable, ", ");
	add(control.detail, ". ");
	return phrase;
}

// A screen resolution in words, any other text as it is: "1920x1080" is spelled out as one word.
inline std::string Spoken(std::string text) {
	unsigned width = 0, height = 0;
	char trailing = '\0';
	if (sscanf_s(text.c_str(), "%ux%u%c", &width, &height, &trailing, 1) != 2) return text;
	char spoken[64]{};
	std::snprintf(spoken, sizeof(spoken), Strings::Current().resolution, width, height);
	return spoken;
}

// A tooltip without the heading that only repeats the control's name: "Hardcore", then what it means.
constexpr std::string_view WithoutHeading(std::string_view tooltip, std::string_view name) {
	if (name.empty() || !tooltip.starts_with(name)) return tooltip;
	const std::string_view rest = tooltip.substr(name.size());
	if (!rest.empty() && rest.front() != '\r' && rest.front() != '\n') return tooltip;
	const size_t text = rest.find_first_not_of("\r\n ");
	return text == std::string_view::npos ? std::string_view{} : rest.substr(text);
}
}
