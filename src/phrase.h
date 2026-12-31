#pragma once

#include <algorithm>
#include <array>
#include <string>
#include <string_view>

// How the parts of what is said of one thing are put together. Pure.
namespace D2RAccess::Phrase {
// `part` after `text`, a sentence apart; nothing for a part that is empty or is all that was said.
void Append(std::string& text, const std::string& part);
// `value` in a format of speech_strings.h that takes one text.
std::string Formatted(const char* format, const std::string& value);
// What such a format says before its text, without the comma: "Picked up" of "Picked up, %s".
std::string Bare(const char* format);
// Whether a line begins with this name, and the name ends there: "Fallen Shaman, left" does not begin with "Fallen".
inline bool Leads(std::string_view name, std::string_view line) {
	if (name.empty() || !line.starts_with(name)) return false;
	line.remove_prefix(name.size());
	constexpr std::array<std::string_view, 9> Ends{",", ".", ":", ";", "\xEF\xBC\x8C", "\xE3\x80\x82", "\xE3\x80\x81", "\xEF\xBC\x9A", "\xEF\xBC\x9B"}; // the last five: full-width
	return line.empty() || std::ranges::any_of(Ends, [&](std::string_view end) { return line.starts_with(end); });
}
}
