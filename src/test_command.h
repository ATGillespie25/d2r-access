#pragma once

#include <array>
#include <cstdint>
#include <optional>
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
	Console, // a line for the loader's console, one of those that MayConsole lets through
	Create,  // an item, as ParseItem reads it
	Look,    // where the player stands and what lies and walks around, as the mod reads it
};
struct Command {
	Verb verb = Verb::Unknown;
	std::string name;
	bool operator==(const Command&) const = default;
};
// One line, a verb and for some a name. Unknown for anything else, and then the line itself is not to be
// logged or sent back: it may be something typed in the wrong place. For the same reason a console line that may not be
// sent, and an item that can't be read, come without their text.
Command Parse(std::string_view line);
std::string_view Word(Verb verb);

// Whether a line may go to the loader's console: its first word is on a closed list, and after `cheat` the second too.
// What switches something on and off, or changes a setting of the loader, is on neither: the loader keeps such settings in
// a folder that the player's own games share. docs/testing.md#set-ups-by-the-loader
bool MayConsole(std::string_view line);

// "<normal|magic|rare|unique> <item code> <bag|x,y>": into the first free place of the bag, or on the ground at that
// subtile of the world.
struct Item {
	enum class Quality : uint8_t { Normal, Magic, Rare, Unique };
	struct Spot { uint32_t x = 0, y = 0; bool operator==(const Spot&) const = default; };
	Quality quality = Quality::Normal;
	std::array<char, 4> code{}; // filled up with spaces, as in the game's tables
	std::optional<Spot> ground; // none for the bag
	bool operator==(const Item&) const = default;
};
std::optional<Item> ParseItem(std::string_view text);

// The keys that Press takes. None of them types a character but Space, so no text can be entered through here.
struct Key {
	std::string_view name;
	int code = 0;
	bool extended = false; // the arrows of the main block, not those of the number pad
	bool presses = false;  // the control the cursor is on
};
const Key* FindKey(std::string_view name);

// How near a key pressed now is to other people. Open: the loader's multiplayer window (which maps a port on the
// player's router as it opens), the party, a trade or the chat is up. Button: the cursor is on the button of that window,
// which only what presses it opens. `focus` and `cursor` are the names of the controls the game's focus and the mod's
// cursor are on.
enum class Others : uint8_t { None, Button, Open };
Others Near(std::span<const std::string> openPanels, std::string_view focus, std::string_view cursor);
// Over an open one only Escape, which shuts it. On the button, what moves or reads and nothing else: an action not
// known to do only that is refused.
bool MayPress(Others others, const Key& key);
bool MayDo(Others others, std::string_view action);
}
