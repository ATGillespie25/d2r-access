#pragma once

#include <string>
#include <string_view>
#include <vector>

// How a control is said, whichever reader found it: name, role, value, state. Pure.
// docs/speech-design.md 10.7
namespace D2RAccess::ControlPhrase {
struct Control {
	std::string name;
	std::string role;                // empty where the kind goes without saying: a conversation's choice, a waypoint
	std::string value;               // what a value control is set to, or the words drawn on it beside its name
	std::vector<std::string> states; // "checked", "undiscovered": every one that is not empty
	bool enabled = true;
};
std::string Say(const Control& control);

// A tooltip without the heading that only repeats the control's name: "Hardcore", then what it means.
constexpr std::string_view WithoutHeading(std::string_view tooltip, std::string_view name) {
	if (name.empty() || !tooltip.starts_with(name)) return tooltip;
	const std::string_view rest = tooltip.substr(name.size());
	if (!rest.empty() && rest.front() != '\r' && rest.front() != '\n') return tooltip;
	const size_t text = rest.find_first_not_of("\r\n ");
	return text == std::string_view::npos ? std::string_view{} : rest.substr(text);
}
}
