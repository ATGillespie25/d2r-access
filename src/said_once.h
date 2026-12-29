#pragma once

#include <string_view>

namespace D2RAccess::SaidOnce {
// A tooltip without the heading that only repeats the control's name: "Hardcore", then what it means.
constexpr std::string_view WithoutHeading(std::string_view tooltip, std::string_view name) {
	if (name.empty() || !tooltip.starts_with(name)) return tooltip;
	const std::string_view rest = tooltip.substr(name.size());
	if (!rest.empty() && rest.front() != '\r' && rest.front() != '\n') return tooltip;
	const size_t text = rest.find_first_not_of("\r\n ");
	return text == std::string_view::npos ? std::string_view{} : rest.substr(text);
}
}
