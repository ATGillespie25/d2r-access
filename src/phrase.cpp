#include "phrase.h"

#include <cstdio>
#include <string_view>
#include <utility>

namespace D2RAccess::Phrase {
void Append(std::string& text, const std::string& part) {
	if (part.empty() || text == part) return;
	if (!text.empty()) text += text.ends_with('.') ? " " : ". ";
	text += part;
}

std::string Formatted(const char* format, const std::string& value) {
	char phrase[160]{};
	std::snprintf(phrase, sizeof(phrase), format, value.c_str());
	return phrase;
}

std::string Bare(const char* format) {
	std::string_view words(format);
	words = words.substr(0, words.find("%s"));
	for (bool cut = true; std::exchange(cut, false);)
		for (const std::string_view end : {" ", ",", "、", "，"})
			if (words.ends_with(end)) { words.remove_suffix(end.size()); cut = true; }
	return std::string(words);
}
}
