#include "text_field_edit.h"

#include "speech_strings.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace D2RAccess::TextField {

namespace {
bool Inside(std::string_view utf8, size_t at) { return at < utf8.size() && (static_cast<unsigned char>(utf8[at]) & 0xC0) == 0x80; }
}

Edit Classify(std::string_view before, std::string_view after) {
	if (before == after) return {};
	const size_t shorter = std::min(before.size(), after.size());
	size_t start = 0;
	while (start < shorter && before[start] == after[start]) ++start;
	while (start && (Inside(before, start) || Inside(after, start))) --start; // whole characters
	size_t end = 0;
	while (end < shorter - start && before[before.size() - 1 - end] == after[after.size() - 1 - end]) ++end;
	while (end && Inside(after, after.size() - end)) --end;
	const auto removed = before.substr(start, before.size() - end - start), added = after.substr(start, after.size() - end - start);
	if (added.empty()) return {EditKind::Removed, std::string(removed)};
	if (removed.empty()) return {EditKind::Added, std::string(added)};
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

CaretKey CaretKeys::Next(const Look& look, uint64_t now) {
	const bool moved = caret_ && look.caret && *caret_ != *look.caret;
	caret_ = look.caret;
	if (look.changed) key_ = CaretKey::None;
	else if (look.pressed != CaretKey::None) {
		key_ = look.pressed;
		patience_.Begin(now);
	}
	if (key_ == CaretKey::None) return key_;
	const bool had = moved && key_ == CaretKey::Moves;
	if (!had && (look.pressed != CaretKey::None || !patience_.Over(now))) return CaretKey::None;
	return std::exchange(key_, CaretKey::None);
}

std::string CountWords(int characters) {
	char words[80]{};
	std::snprintf(words, sizeof(words), characters == 1 ? Strings::Current().oneCharacter : Strings::Current().characters, characters);
	return words;
}

}
