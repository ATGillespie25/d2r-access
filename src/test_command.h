#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// The lines a runner sends to test mode, and what test mode won't do. Pure. docs/background/driving.md
namespace D2RAccess::TestCommand {
enum class Verb : uint8_t {
	Unknown,
	Do,      // an action of the mod by the name it is registered with, as if its key were tapped
	Hold,    // the same, and the key stays down
	Release, // until this, or until the runner is gone
	Press,   // a key of the game's own, by name (Keys below). Hold and Release take one too
	Type,    // a text, letter after letter, where a text has the keys
	Walked,  // while a key is held: answered once the character is so many subtiles away, or stands
	Quiet,   // while a key is held, in the place of Settle: once nothing more is said
	Settle,  // answered once the mod has nothing more to do or say
	Status,
	Names,   // every name that Do takes
	Console, // a line for the loader's console, one of those that MayConsole lets through
	Create,  // an item, as ParseItem reads it
	Look,    // where the player stands and what lies and walks around, as the mod reads it
	Make,    // a set-up, as situation_command.h reads it
};
struct Command { // never logged by its name for Type: Shown says it
	Verb verb = Verb::Unknown;
	std::string name;
	bool operator==(const Command&) const = default;
};
// One line, a verb and for some a name. Unknown for anything else, and then the line itself is not to be
// logged or sent back: it may be something typed in the wrong place. For the same reason a console line that may not be
// sent, and an item or a set-up that can't be read, come without their text.
Command Parse(std::string_view line);
// The command for the log and for answers: of a text only how long it is, for it may be a password.
std::string Shown(const Command& command);
std::string_view Word(Verb verb);

// Whether a line may go to the loader's console: its first word is on a closed list, and after `cheat` the second too.
// What switches something on and off, or changes a setting of the loader, is on neither: the loader keeps such settings in
// a folder that the player's own games share. docs/background/set-ups.md#set-ups-by-the-loader
bool MayConsole(std::string_view line);

// "<normal|magic|rare|unique> <item code> bag": into the first free place of the bag. Not onto the ground, where the one
// try ended the game (docs/engine-facts.md#the-loaders-cheats).
struct Item {
	enum class Quality : uint8_t { Normal, Magic, Rare, Unique };
	Quality quality = Quality::Normal;
	std::array<char, 4> code{}; // filled up with spaces, as in the game's tables
	bool identified = true; // a set-up may ask for one that is not
	bool operator==(const Item&) const = default;
};
std::optional<Item> ParseItem(std::string_view text);

// What Type takes: letters, digits, space, comma, - and _. No slash, with which a line of chat becomes an order to the
// game or the loader, and nothing that opens the loader's console.
bool IsText(std::string_view text);
// How many subtiles Walked waits for; nothing for what is no such number.
std::optional<int> Distance(std::string_view text);

// The keys that Press and Hold take. An action of the mod has none of these names (tests/test_command_tests.cpp).
struct Key {
	// Text: only where a text has the keys. TextOrRow: also on a character of the main menu's list. Modifier: only held
	enum class Use : uint8_t { Any, Text, TextOrRow, Modifier };
	std::string_view name;
	int code = 0;
	bool extended = false; // the arrows of the main block, not those of the number pad
	bool presses = false;  // the control the cursor is on
	Use use = Use::Any;
};
const Key* FindKey(std::string_view name);

// How near a key pressed now is to other people. Open: the loader's multiplayer window (which maps a port on the
// player's router as it opens), the party, a trade or the chat is up. Button: the cursor is on the button of that window,
// which only what presses it opens. `focus` and `cursor` are the names of the controls the game's focus and the mod's
// cursor are on. OwnChat: the chat is open and nothing else of these, and `alone` says that nobody else is in the game to
// read it.
enum class Others : uint8_t { None, Button, OwnChat, Open };
Others Near(std::span<const std::string> openPanels, std::string_view focus, std::string_view cursor, bool alone);
// Over an open one only Escape, which shuts it. On the button, what moves or reads and nothing else: an action not
// known to do only that is refused. In the chat the loader calls no action. `text`: a box of text or the chat has the
// keys, or the cursor is on such a box. `row`: the cursor is on a character that is the test's.
bool MayPress(Others others, const Key& key, bool text, bool row = false);
bool MayDo(Others others, std::string_view action);
bool MayType(Others others, bool text);
}
