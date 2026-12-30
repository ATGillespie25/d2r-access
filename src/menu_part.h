#pragma once

#include "click_modifiers.h"
#include "menu_cells.h"
#include "menu_order.h"
#include "menu_view.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace D2RL { struct PluginContext; }

// What a screen has to say to be a menu: which panels are its own and which lists they hold. All the rest is the
// layer's (menu_layer.h): moving, what is remembered, landing, the pointer, speaking, the keys. A part is one row of
// functions in the table of menu_parts.cpp. No part moves the cursor, speaks or reads a key; `press` alone may speak,
// for the outcome of what it did. docs/menus.md
namespace D2RAccess::MenuPart {
using MenuOrder::Id;
using Controls = std::span<const MenuView::Control>; // of the part's own panels, in the order the game has them
using MenuCells::Hand;

struct Stop {
	Id id = 0;         // the same thing keeps its own when the menu is built anew; no two in the menu are alike
	int control = -1;  // index into Controls; -1 behind a tab that is not open
	GridJump::Cell cell; // in a control of several places: which. An item's is its top left cell
};
struct List {
	Id id = 0;         // as a stop's. A list whose stops belong to a tab or a page has that in its id
	std::string name;  // said as the cursor comes into the list; empty is never said
	std::string opening; // said instead when it is the first list the cursor is in; empty is `name`
	Id section = 0;    // lists that share one are one heading: between them no name is said, as the key that turned
	                   // from one to the other has said it. 0 is the list's own
	std::vector<Stop> stops; // in the order Down walks them; with none, the list is passed over
	Id opens = 0;      // where it is entered when nothing was left in it; its first stop when 0
	Id chosen = 0;     // the row the game has chosen: a change of it is where the list is come back to
	bool gamesFocus = false; // with nothing left in it, it is entered where the game's focus or the top left is
	int grid = -1;     // with an item in hand this grid is walked cell by cell, instead of the stops
	int tab = -1;      // the control that opens it, and which of its places; -1 for a list that is always shown
	GridJump::Cell tabCell;
	bool shown = true; // false while another tab is open. Its stops may then be known or not
};
// How long the places left in a part's lists are remembered.
enum class Keep : uint8_t {
	Panels, // while one of its panels is open
	Visit,  // until play goes on or a pad takes the menus
	Game,   // until the game is left
};
struct Layout {
	std::vector<List> lists; // left to right. With none, and nothing left out, the part has no order for this menu
	size_t enter = 0;        // the list the panel opens on
	Keep keep = Keep::Panels;
	bool values = false;     // it has values of its own that Left and Right change, so they change no list
	std::vector<int> leftOut; // the controls dropped on purpose. One in no list and not here gets a list of the layer's
	bool chooses = false; // as the panel is opened, `enter` and that list's `opens` stand over what was left
};

// A stop of a list, for the functions that are asked about one.
struct At { Controls controls; const List& list; const Stop& stop; };
enum class Button : uint8_t { Left, Right }; // A and Enter are the left
struct Press {
	const D2RL::PluginContext* context = nullptr;
	uint64_t now = 0;
	Button button = Button::Left;
	ClickModifiers::Keys with;
};
// What is to become of a press. A part that has something that can't be taken back says so here, and the layer does the
// asking: it says `words`, and only a second press of the same thing goes through. docs/menus.md
struct Check {
	enum class Kind : uint8_t {
		Go,     // as any press
		Refuse, // `words` say why, and nothing is clicked
		Ask,    // `words` ask, and the next press does it
	} kind = Kind::Go;
	std::string words;
	uint64_t state = 0; // the question ends when this changes
	bool more = false;  // the part has more to say of it (`more`), once it can
};

struct Part {
	const char* name; // for the log
	bool (*owns)(std::string_view panel);
	Layout (*read)(Controls controls, const Hand& hand);
	// The words of a stop when they are known at once. Without it, or empty, the readers name the stop as they do the
	// game's focus, and after a moment the cursor does.
	std::string (*line)(const At& at) = nullptr;
	// What the key that asks again adds: a row and column.
	std::string (*where)(const At& at) = nullptr;
	// What A, D or Enter does there, when that is not a plain click. True when it was dealt with.
	bool (*press)(const At& at, const Press& press) = nullptr;
	// What Left or Right does there, when it is a value of the part's own. True when it was dealt with.
	bool (*step)(const At& at, bool up, const Press& press) = nullptr;
	// The words of a cell of the list's grid, with an item in hand.
	std::string (*cell)(Controls controls, const List& list, GridJump::Cell cell, const Hand& hand) = nullptr;
	// What U says in the list with an empty hand: the room left in it. Empty where that means nothing.
	std::string (*room)(Controls controls, const List& list) = nullptr;
	// Asked before a press goes to `press` or to the game.
	Check (*check)(const At& at, const Press& press) = nullptr;
	// The rest of a question's words, polled while it stands; empty until they can be told.
	std::string (*more)(const At& at, uint64_t now) = nullptr;
	// Whether a stop can be used now. With it, U with an empty hand goes to the next that can, through the part's lists
	// and round, and says `room` when none can.
	bool (*takes)(const At& at) = nullptr;
	// Enter is the cursor's on its stops from the moment the menu opens, before a key has moved the cursor.
	bool enterAtOnce = false;
};

// ---- what parts share (menu_part.cpp) ----

// An id that the same words have again. Never 0.
Id IdOf(std::string_view words);
// The ids of controls by panel and name, and by their turn where a panel has several of a name.
std::vector<Id> Ids(Controls controls);
// The controls of `which` in reading order: rows from the top, each from the left.
std::vector<size_t> Reading(Controls controls, std::vector<size_t> which);
// The controls of `which` that a table names, in its order, then the rest in reading order: before the one named `last`,
// at the end when that is not there.
std::vector<size_t> Ordered(Controls controls, std::span<const size_t> which, std::span<const std::string_view> table, std::string_view last = {});
// Whether one of them has several places, which only a part that knows its cells can list.
bool HasGrid(Controls controls);
}
