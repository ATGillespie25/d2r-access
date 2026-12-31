#pragma once

#include "ui_text.h"

#include <functional>
#include <string>
#include <string_view>

// Whether the text of a dialogue is read, or left to the game's own voice: two voices at once
// cannot be followed with one ear (docs/speech-design.md, section 8). Pure: npc_speech.h reads the
// game's option, game_text_reader.cpp speaks. docs/native-ui.md
namespace D2RAccess::DialogueVoice {

// The game's NPC Speech option. Unknown when it could not be read.
enum class Option { Unknown, AudioOnly, TextOnly, AudioAndText };

// The option for one of its layout state names (SoundOptionsPanelHD.json); Unknown for any other.
Option FromState(std::string_view state);
// Its name in the log.
std::string_view Name(Option option);
// Whether the game speaks dialogue. False when unknown: hearing it twice is better than not at all.
// The option is all that is known, so a single line with no recording counts as voiced.
bool Voiced(Option option);

// An announcement parted into what is spoken now and what is left to the game's voice.
struct Split { std::string say, held; };
// Only the body of a dialogue (UiText::Surface::Narrative) is ever held; the option in focus beside
// it, choices, the journal and the game's hints are always said. `readOver`: the player's setting
// that voiced dialogue is read as well.
Split Part(const UiText::Readout& readout, const UiText::Announcement& announcement, Option option, bool readOver);

// Whether a game message is the player's character saying that something can't be done, "claudetest says: I can't use this
// yet.", which the voice has said. `text`: the game's text of a key. A friend's voice commands and chat are none of it.
bool OwnRefusal(std::string_view message, const std::function<std::string(std::string_view)>& text);

// Tells a line held back now from one held before and come to again, such as when a prompt over it
// closes, so that each is logged once while its dialogue is open.
class HeldLines {
public:
	bool Fresh(std::string_view text);
	void Closed() { last_.clear(); } // no dialogue is open
private:
	std::string last_;
};

}
