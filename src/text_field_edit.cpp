#include "text_field_edit.h"

#include "speech_strings.h"

#include <algorithm>
#include <cstdio>

namespace D2RAccess::TextField {

Edit Classify(std::string_view before, std::string_view after) {
	if (before == after) return {};
	if (after.size() < before.size() && before.substr(0, after.size()) == after)
		return {EditKind::Removed, std::string(before.substr(after.size()))};
	if (after.size() > before.size() && after.substr(0, before.size()) == before)
		return {EditKind::Added, std::string(after.substr(before.size()))};
	return {EditKind::Replaced, std::string(after)};
}

int Characters(std::string_view utf8) {
	return static_cast<int>(std::ranges::count_if(utf8, [](char byte) { return (static_cast<unsigned char>(byte) & 0xC0) != 0x80; }));
}

std::string At(std::string_view utf8, size_t caret) {
	const auto& strings = Strings::Current();
	size_t from = 0;
	const auto next = [&utf8](size_t at) {
		do ++at; while (at < utf8.size() && (static_cast<unsigned char>(utf8[at]) & 0xC0) == 0x80);
		return at;
	};
	while (caret-- && from < utf8.size()) from = next(from);
	if (from >= utf8.size()) return strings.textBlank;
	return utf8[from] == ' ' ? strings.spaceKey : std::string(utf8.substr(from, next(from) - from));
}

CaretKey CaretKeys::Next(CaretKey pressed, bool changed) {
	if (changed) left_ = 0;
	else if (pressed != CaretKey::None) { left_ = Updates; key_ = pressed; }
	else if (left_ && --left_ == 0) return key_;
	return CaretKey::None;
}

std::string CountWords(int characters) {
	char words[80]{};
	std::snprintf(words, sizeof(words), characters == 1 ? Strings::Current().oneCharacter : Strings::Current().characters, characters);
	return words;
}

}
