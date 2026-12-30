#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

// The arrow rules of a menu that goes in a set order. A menu is one or more lists of stops; a screen says
// which they are (front_menu_order.h) and this says where a key goes. Up and Down move through one list and
// never leave it. Tab goes to the next list, on the stop last left there, and Left and Right do the same; on
// a screen with values Left and Right are the values'. With one list, Tab and Left and Right act as Down and
// Up. An arrow or Tab that moves is undone by its opposite. Pure, no game types. docs/keyboard-play.md
namespace D2RAccess::MenuOrder {
// A stop, or a list. The screen chooses them, and the same thing keeps its own across rebuilds. 0 is none.
using Id = uint64_t;

struct List {
	Id id = 0;
	std::vector<Id> stops; // in the order Down walks them; a list with none is passed over
	Id opens = 0;          // where a list not stood in yet is entered; its first stop when 0 or absent
};
enum class Key : uint8_t { Up, Down, Left, Right, NextList, PreviousList, First, Last };
struct Rules {
	bool wrap = true;    // a step past an end goes round to the other; otherwise it stays
	bool held = false;   // the key repeats by being held: it stops at an end, and says nothing there
	bool values = false; // the screen has values, so Left and Right only change them
};
enum class Outcome : uint8_t {
	Moved,  // to `to`, which is read
	Stays,  // where it was, which is read again
	Silent, // where it was, with nothing said
	Value,  // Left or Right on a screen with values: the control's to act on
};
struct Move { Outcome outcome = Outcome::Silent; Id to = 0; };
// Which list a stop is in, its place there counted from 0, and how long the list is.
struct Position { size_t list = 0, stop = 0, count = 0; };

// The stop each list was left on. It outlives a rebuild of the menu, and ends when the screen says.
class Memory {
public:
	// The cursor is, or was last, on `stop`; nothing for a stop of no list.
	void Stand(std::span<const List> lists, Id stop);
	// Where `list` is entered: the stop left there; if that is gone, the one now in its place; with nothing
	// left there, `opens`. 0 for an empty list.
	Id Recall(const List& list) const;
	// Where the menu is entered: the list last stood in, else the first that has a stop. 0 with none.
	Id Entrance(std::span<const List> lists) const;
	void Clear() { left_.clear(); last_ = 0; }
private:
	struct Left { Id stop = 0; size_t at = 0; };
	std::map<Id, Left> left_;
	Id last_ = 0;
};

std::optional<Position> Find(std::span<const List> lists, Id stop);
// What `key` does with the cursor on `at`, and remembers it. From a stop of no list every key goes to
// Memory::Entrance; with no stop anywhere the answer is Silent with `to` 0.
Move Press(std::span<const List> lists, Id at, Key key, const Rules& rules, Memory& memory);
}
