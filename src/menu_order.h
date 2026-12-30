#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

// The arrow rules of a menu. A menu is one or more lists of stops; its parts say which they are (menu_part.h)
// and this says where a key goes. Up and Down move through one list and never leave it. Tab goes to the next
// list, on the stop last left there, and Left and Right do the same; on a screen with values Left and Right are
// the values'. With one list, Tab and Left and Right act as Down and Up. An arrow or Tab that moves is undone by
// its opposite. Pure, no game types. docs/menus.md
namespace D2RAccess::MenuOrder {
// A stop, or a list. The screen chooses them, and the same thing keeps its own across rebuilds. 0 is none.
using Id = uint64_t;

struct List {
	Id id = 0;
	std::vector<Id> stops; // in the order Down walks them; a list with none is passed over
	Id opens = 0;          // where a list not stood in yet is entered; its first stop when 0 or absent
	bool shown = true;     // false behind a tab: it is gone to by opening that, and may not know its stops yet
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
	Turn,   // to `list`, whose tab has to be opened first; the cursor is still where it was
};
struct Move { Outcome outcome = Outcome::Silent; Id to = 0, list = 0; };
// One step along `count` places in a row. `past`: it met an end, and went round it only with `wrap`.
struct Step { size_t at = 0; bool past = false; };
Step Next(size_t at, size_t count, int delta, bool wrap);
// Which list a stop is in, its place there counted from 0, and how long the list is.
struct Position { size_t list = 0, stop = 0, count = 0; };

// The stop each list was left on, and which list last. It outlives a rebuild of the menu. The lists of a menu under
// a dialog are not open while the dialog is, so what is done there does not touch which of them was last.
class Memory {
public:
	// The cursor is, or was last, on `stop`; nothing for a stop of no list.
	void Stand(std::span<const List> lists, Id stop);
	// `list` is come back to on `stop`, the one at `at` in it, without being the list last stood in for that.
	void Keep(Id list, Id stop, size_t at);
	// Where `list` is entered: the stop left there; if that is gone, the one now in its place; with nothing
	// left there, `opens`. 0 for an empty list.
	Id Recall(const List& list) const;
	// The list last stood in of these, nothing when none was.
	std::optional<size_t> Last(std::span<const List> lists) const;
	// Where the menu is entered: the list last stood in, else the first that has a stop. 0 with none.
	Id Entrance(std::span<const List> lists) const;
	void Forget(Id list) { left_.erase(list); }
	void Clear() { left_.clear(); }
private:
	struct Left { Id stop = 0; size_t at = 0; uint64_t stood = 0; }; // `stood`: counted up, 0 for never
	std::map<Id, Left> left_;
	uint64_t stood_ = 0;
};

std::optional<Position> Find(std::span<const List> lists, Id stop);
// What `key` does with the cursor on `at`, and remembers it. From a stop of no list every key goes to
// Memory::Entrance; with no stop anywhere the answer is Silent with `to` 0.
Move Press(std::span<const List> lists, Id at, Key key, const Rules& rules, Memory& memory);
}
