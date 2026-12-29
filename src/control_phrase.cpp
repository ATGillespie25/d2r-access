#include "control_phrase.h"

#include "speech_strings.h"

namespace D2RAccess::ControlPhrase {
namespace {
void Append(std::string& phrase, std::string_view part) {
	if (part.empty()) return;
	if (!phrase.empty()) phrase += ", ";
	phrase += part;
}
}

std::string Say(const Control& control) {
	std::string phrase = control.name;
	Append(phrase, control.role);
	Append(phrase, control.value);
	for (const std::string& state : control.states) Append(phrase, state);
	if (!control.enabled) Append(phrase, Strings::Current().unavailable);
	return phrase;
}
}
