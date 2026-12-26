#include "dialogue_voice.h"

namespace D2RAccess::DialogueVoice {

Option FromState(std::string_view state) {
	if (state == "OptionsMenuNPCSpeechAudioOnly") return Option::AudioOnly;
	if (state == "OptionsMenuNPCSpeechTextOnly") return Option::TextOnly;
	if (state == "OptionsMenuNPCSpeechAudioAndText") return Option::AudioAndText;
	return Option::Unknown;
}

std::string_view Name(Option option) {
	switch (option) {
	case Option::AudioOnly: return "audio only";
	case Option::TextOnly: return "text only";
	case Option::AudioAndText: return "audio and text";
	case Option::Unknown: break;
	}
	return "unknown";
}

bool Voiced(Option option) { return option == Option::AudioOnly || option == Option::AudioAndText; }

Split Part(const UiText::Readout& readout, const UiText::Announcement& announcement, Option option, bool readOver) {
	if (readOver || !Voiced(option) || readout.surface != UiText::Surface::Narrative || announcement.text == announcement.focus)
		return {announcement.text, {}};
	return {announcement.focus, readout.body};
}

bool HeldLines::Fresh(std::string_view text) {
	if (text == last_) return false;
	last_ = text;
	return true;
}

}
