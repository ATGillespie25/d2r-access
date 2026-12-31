#include "dialogue_voice.h"

#include <algorithm>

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

bool OwnRefusal(std::string_view message, const std::function<std::string(std::string_view)>& text) {
	// Of the game's subtitles for its characters (local/lng/strings/vo.json, 3.4.95041) those that answer the player's own
	// order: "Impossible.", "Not enough mana.", "I can't use this yet.", "It's Locked." The others are commands to a party.
	static constexpr const char* Keys[] = {"Playersubtitles00", "Playersubtitles01", "Playersubtitles17", "Playersubtitles18",
		"Playersubtitles21", "Playersubtitles22", "Playersubtitles23", "Playersubtitles24", "Playersubtitles25",
		"Playersubtitles26", "Playersubtitles27", "Playersubtitles28"};
	constexpr std::string_view Slot = "%s";
	const std::string says = text("DialogSpeakerFormatString"); // "%s says: %s"
	if (!says.starts_with(Slot) || !says.ends_with(Slot) || says.size() <= 2 * Slot.size()) return false;
	const std::string between = says.substr(Slot.size(), says.size() - 2 * Slot.size());
	return std::ranges::any_of(Keys, [&](const char* key) {
		const std::string line = text(key);
		return !line.empty() && message.size() > between.size() + line.size() && message.ends_with(between + line);
	});
}

bool HeldLines::Fresh(std::string_view text) {
	if (text == last_) return false;
	last_ = text;
	return true;
}

}
