#pragma once

#include <string>

// How the parts of what is said of one thing are put together. Pure.
namespace D2RAccess::Phrase {
// `part` after `text`, a sentence apart; nothing for a part that is empty or is all that was said.
void Append(std::string& text, const std::string& part);
// `value` in a format of speech_strings.h that takes one text.
std::string Formatted(const char* format, const std::string& value);
// What such a format says before its text, without the comma: "Picked up" of "Picked up, %s".
std::string Bare(const char* format);
}
