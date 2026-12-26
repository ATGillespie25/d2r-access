#include "phrase.h"

#include <cstdio>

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
}
