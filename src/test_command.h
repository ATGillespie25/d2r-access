#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

// The lines a runner sends to test mode, and what test mode won't do. Pure. docs/testing.md#in-the-background
namespace D2RAccess::TestCommand {
enum class Verb : uint8_t {
	Unknown,
	Do,      // an action of the mod by the name it is registered with, as if its key were tapped
	Hold,    // the same, and the key stays down
	Release, // until this, or until the runner is gone
	Press,   // a key of the game's own, by name (Keys below)
	Settle,  // answered once the mod has nothing more to do or say
	Status,
	Names,   // every name that Do takes
};
struct Command {
	Verb verb = Verb::Unknown;
	std::string name;
	bool operator==(const Command&) const = default;
};
// One line, a verb and for the first five a name. Unknown for anything else, and then the line itself is not to be
// logged or sent back: it may be something typed in the wrong place.
Command Parse(std::string_view line);
std::string_view Word(Verb verb);

// The keys that Press takes. None of them types a character but Space, so no text can be entered through here.
struct Key {
	std::string_view name;
	int code = 0;
	bool extended = false; // the arrows of the main block, not those of the number pad
};
const Key* FindKey(std::string_view name);

// Whether a key pressed now could reach other people: the loader's multiplayer window (which maps a port on the
// player's router as it opens), the button that opens it, the party, a trade and the chat. `focus` is the name of the control
// the cursor is on.
bool ReachesOthers(std::span<const std::string> openPanels, std::string_view focus);
}
