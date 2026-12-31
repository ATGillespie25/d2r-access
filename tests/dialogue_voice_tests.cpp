#include "control_state.h"
#include "dialogue_voice.h"
#include "npc_speech.h"
#include "speech_strings.h"
#include "test_support.h"

#include <cstring>
#include <iterator>
#include <optional>

using namespace D2RAccess;
using namespace D2RAccess::DialogueVoice;
using UiText::Readout, UiText::Surface;

namespace {
std::optional<int> storedIndex;
bool askedForNpcSpeech = false;

// What the reader announces of a readout it has not said before.
UiText::Announcement Announce(const Readout& readout) {
	UiText::Reader reader;
	(void)reader.Update(readout, 0);
	return reader.Update(readout, 1000);
}
Split Heard(const Readout& readout, Option option, bool readOver) { return Part(readout, Announce(readout), option, readOver); }

constexpr Option Options[] = {Option::Unknown, Option::AudioOnly, Option::TextOnly, Option::AudioAndText};
}

namespace D2RAccess::ControlState {
std::optional<int> Index(const Generated::WidgetEntry& widget, std::string_view) {
	askedForNpcSpeech = std::strcmp(widget.updateCommand, "SetNPCSpeech") == 0;
	return storedIndex;
}
}

int main() {
	Strings::Select(Strings::Language::enUS);

	// The option, through the game's own control in the generated catalog.
	Check(NpcSpeech::Current() == Option::Unknown && askedForNpcSpeech, "an option that cannot be read is unknown");
	storedIndex = 0;
	Check(NpcSpeech::Current() == Option::AudioOnly, "the first state is audio only");
	storedIndex = 1;
	Check(NpcSpeech::Current() == Option::TextOnly, "the second is text only");
	storedIndex = 2;
	Check(NpcSpeech::Current() == Option::AudioAndText, "the third is audio and text");
	for (const int outside : {-1, 3}) {
		storedIndex = outside;
		Check(NpcSpeech::Current() == Option::Unknown, "a value that is no state is unknown");
	}
	Check(FromState("") == Option::Unknown && FromState("OptionsMenuNPCSpeechSomethingNew") == Option::Unknown,
		"nor is a state of a later game taken for one of these");

	// A dialogue's words under each value, the setting both ways.
	Readout dialogue;
	dialogue.context = "ScrollSpeechPanel";
	dialogue.surface = Surface::Narrative;
	dialogue.body = "There is a place of great evil in the wilderness.";
	for (const Option option : Options) {
		const auto quiet = Heard(dialogue, option, false);
		const auto over = Heard(dialogue, option, true);
		Check(over.say == dialogue.body && over.held.empty(), "with the setting on dialogue is always read");
		if (option == Option::AudioOnly || option == Option::AudioAndText)
			Check(quiet.say.empty() && quiet.held == dialogue.body, "voiced dialogue is left to the voice");
		else Check(quiet.say == dialogue.body && quiet.held.empty(), "text only and an unknown option are read");
	}

	// A control beside the words is still said, alone.
	auto withControl = dialogue;
	withControl.option = "Close";
	withControl.focusKey = "3";
	auto split = Heard(withControl, Option::AudioAndText, false);
	Check(split.say == "Close" && split.held == dialogue.body, "the control in focus is said without the words beside it");
	split = Heard(withControl, Option::TextOnly, false);
	Check(split.say == dialogue.body + " Close" && split.held.empty(), "and with them when there is no voice");
	UiText::Reader reader;
	(void)reader.Update(withControl, 0);
	(void)reader.Update(withControl, 1000);
	withControl.option = "Back";
	withControl.focusKey = "4";
	(void)reader.Update(withControl, 2000);
	split = Part(withControl, reader.Update(withControl, 3000), Option::AudioAndText, false);
	Check(split.say == "Back" && split.held.empty(), "a move of the focus holds nothing back again");
	Check(reader.Repeat() == dialogue.body + " Back", "and the words stay there to be asked for");

	// Everything that is not a dialogue's words is read whatever the option.
	Readout choices;
	choices.context = "NpcDialogPanel";
	choices.surface = Surface::Menu;
	choices.body = "Akara";
	choices.option = "Den of Evil";
	choices.focusKey = "4";
	Readout journal = choices;
	journal.context = "QuestLogPanelExpansion";
	journal.body = "Den of Evil";
	journal.option = "Kill all the monsters.";
	Readout tip = dialogue;
	tip.surface = Surface::Tip;
	for (const Option option : Options) {
		split = Heard(choices, option, false);
		Check(split.say == "Akara. Den of Evil" && split.held.empty(), "choices are read");
		split = Heard(journal, option, false);
		Check(split.say == "Den of Evil. Kill all the monsters." && split.held.empty(), "so is the journal");
		split = Heard(tip, option, false);
		Check(split.say == tip.body && split.held.empty(), "and the game's own hints");
	}

	// The character's own voice, 22:43:36 on 2026-12-30, beside the reason that was still to come.
	const auto game = [](std::string_view key) {
		return std::string(key == "DialogSpeakerFormatString" ? "%s says: %s" : key == "Playersubtitles21" ? "I can't use this yet."
			: key == "Playersubtitles03" ? "Help!" : "");
	};
	Check(OwnRefusal("claudetest says: I can't use this yet.", game), "a refusal in the character's voice is left to it");
	for (const char* message : {"Bob says: Help!", "Bob: I can't use this yet.", "claudetest says: I will cleanse this wilderness.", " says: ", ""})
		Check(!OwnRefusal(message, game), "a friend's call, chat and everything else is read");
	Check(!OwnRefusal("claudetest says: I can't use this yet.", [](std::string_view) { return std::string{}; }), "without the game's text nothing is held back");

	HeldLines lines;
	Check(lines.Fresh("One") && !lines.Fresh("One"), "a line come to again is not logged again");
	Check(lines.Fresh("Two"), "the next line is");
	lines.Closed();
	Check(lines.Fresh("Two"), "and so is the same line in a new dialogue");
	Passed();
}
