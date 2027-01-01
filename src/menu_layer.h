#pragma once

#include "menu_ask.h"
#include "menu_cells.h"
#include "menu_order.h"
#include "menu_part.h"

#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

// The one menu of the mod: every open panel's lists in a row, whatever part they come from, and one cursor over them.
// It asks the parts (menu_part.h) for the lists, decides where a key goes, what is remembered and where the cursor is
// after the menu changed. Pure: menu_parts.cpp joins it to the open menu, menu_cursor_service.cpp lands and speaks.
// docs/menus.md
namespace D2RAccess::MenuLayer {
using MenuCells::Hand;
using MenuOrder::Id;

// A place of the menu: a control, by its index in the view last read, and which of its cells.
struct Spot {
	int control = -1;
	GridJump::Cell cell;
	bool operator==(const Spot&) const = default;
	explicit operator bool() const { return control >= 0; }
};
// `to` is where the cursor goes; with Turn, the tab to open for it.
struct Move { MenuOrder::Outcome outcome = MenuOrder::Outcome::Silent; Spot to; };
// What the key for the next usable place comes to: with Say, `say` is its words; with Stays it is read again.
struct Usable {
	enum class Kind : uint8_t { Moved, Turn, Stays, Say, NoRoom, Unavailable } kind = Kind::Unavailable;
	Spot to;
	std::string say;
};
// What became of a press: the plain click is to follow, or the part has done with it, or `say` is said and no more, or a
// held item lies over more than the one other it can change places with.
struct Acted {
	enum class Kind : uint8_t { Click, Done, Say, NoRoom } kind = Kind::Click;
	std::string say;
};
// Where the cursor is after the menu was read again. `same`: on the thing it was on.
struct Settled { Spot to; bool same = false; };

class Menu {
public:
	// The open menu. `open`: every open panel, the oldest first, and those under a dialog too.
	void Read(std::span<const MenuPart::Part> parts, std::vector<MenuView::Control> view, std::span<const std::string> open, const Hand& hand = {});
	// Whether every panel of the menu has a part and there is a stop at all. Without that nothing below has an answer.
	bool Holds() const { return holds_; }

	// `back`: where the cursor goes back to, as what covered the menu closed. `now`: where it is, if that is still
	// there. `stays`: false when it is nowhere, or the menu is to be entered afresh. No place in the answer: enter it.
	Settled Settle(Spot back, Spot now, bool stays);
	// Where the menu is entered. `games`: where the game's focus or the top left would enter it.
	Move Entrance(Spot games);
	// The cursor is there. The name of its list when it came into that, empty when there is only one.
	std::string Stand(Spot at);
	// It is on something the menu does not know, or nowhere.
	void Leave() { at_ = {}; heading_ = 0; }
	Move Press(Spot at, MenuOrder::Key key, bool held, bool wrap);
	// A tab is opening for the cursor, and Settle will put it there; or it did not open, and the cursor stays.
	bool Turning() const { return turning_ != 0; }
	void GiveUp() { turning_ = 0; refused_ = true; }

	// U: with an item in hand the next free place of the grid the cursor is in, with `back` the one before; with an
	// empty hand what the part says of the room there.
	Usable Next(Spot at, bool back);
	// Page Up and Down where the cursor's list is behind a tab: the part's next and previous such list, not round.
	// Nothing where it is not.
	std::optional<Move> TurnTab(Spot at, int delta);

	// Of a stop, or of a cell of a grid with the hand full, from its part.
	std::string Line(Spot at) const;
	bool Step(Spot at, bool up, const MenuPart::Press& press) const;
	// Of a press there: asked first where the part says so, whether or not the parts have the whole menu.
	Acted Act(Spot at, const MenuPart::Press& press);
	// The asking itself, for a thing named by its id: what Act does with a part's check, and what the controller's press
	// goes through, whose place is not in the menu as read (skill_pad_ask.h). Say: asked. Done: too soon. Click: answered.
	// `more`: there are words still to come. `open`: the open panels, over which the question stands.
	Acted Asked(Id stop, const MenuPart::Check& check, ClickModifiers::Keys with, uint64_t now, bool more, std::span<const std::string> open);
	// Whether a press now would answer a question standing about `stop`.
	bool Answerable(Id stop, uint64_t state, ClickModifiers::Keys with, uint64_t now) const;
	bool Standing(Id stop) const { return question_.Stands(stop); }
	// Drops a question once the open panels are others than it was asked over.
	void Over(std::span<const std::string> open);
	// Whether a question standing about `stop` has words still to say, and that they were said.
	bool MoreOwed(Id stop) const { return question_.More() && question_.Stands(stop); }
	void Told() { question_.Told(); }
	// The rest of a question's words, once; empty when there is none to say now.
	std::string Follow(Spot at, uint64_t now);
	// The two keys that press are up; a question standing is not to be answered.
	void KeysUp() { question_.Released(); }
	void Unask() { question_.Drop(); }
	bool Asking() const { return question_.Pending(); }
	// Whether Enter is the cursor's there before a key has moved it.
	bool AtOnce(Spot at) const;
	// The list's name alone for a cell. Else "2/11", then the list's name if there are more, then what the part adds. Empty for no stop.
	std::string Where(Spot at) const;

	// The visit to the menus ends.
	void Release();
	// The game is left.
	void NewGame();

	// For the log, and for tests: the lists in their row, and the controls no part has put in one.
	std::vector<const MenuPart::List*> Lists() const;
	int ControlOf(const MenuPart::List& list, const MenuPart::Stop& stop) const;
	const std::vector<size_t>& Lost() const { return lost_; }

private:
	// The panels of one part that are in the menu, with each control's place in the whole view.
	struct Open {
		const MenuPart::Part* part = nullptr;
		std::vector<MenuView::Control> controls;
		std::vector<int> view;
		size_t first = 0, enter = 0; // its first list in the row, and the one it opens on
		bool chooses = false;
	};
	struct Row { size_t open = 0; MenuPart::List list; };
	struct Found { size_t row = 0, stop = 0; };
	struct Seen { Id chosen = 0; size_t count = 0; };
	// Where the cursor was last known to be. With the hand full in a grid it is on a cell, and `stop` is 0.
	struct Cursor { Id list = 0, stop = 0; size_t row = 0, at = 0; GridJump::Cell cell; std::string panel; };

	// A stop of a part that asks or answers Enter at once, read for it alone: the parts need not have the whole menu.
	struct Own {
		const MenuPart::Part* part = nullptr;
		std::vector<MenuView::Control> controls;
		MenuPart::List list;
		MenuPart::Stop stop;
		MenuPart::At At() const { return {controls, list, stop}; }
	};
	std::optional<Own> Resolve(Spot at) const;
	std::optional<Found> Find(Spot at) const;
	std::optional<size_t> RowOf(Id list) const;
	std::optional<size_t> GridAt(Spot at) const;  // the list walked by cells now, that has this place
	bool ByCell(const Row& row) const { return hand_.full && row.list.grid >= 0; }
	Spot SpotOf(const Row& row, const MenuPart::Stop& stop) const;
	Spot SpotOf(const Row& row, Id stop) const;
	Move Enter(size_t row);
	Settled Kept();
	std::optional<size_t> Beside() const;         // the list to go to when the cursor's own is gone or its tab shut
	bool Counts(size_t row) const { return !order_[row].stops.empty() || !order_[row].shown; }
	const GridJump::Grid& GridOf(const Row& row) const { return opens_[row.open].controls[static_cast<size_t>(row.list.grid)].grid; }
	void Watch(const MenuPart::List& list);
	template <class Rule> void Forget(Rule&& ends); // the lists whose memory `ends` says ends

	std::vector<Open> opens_; // those with a control in the menu, then one for what they put nowhere
	std::vector<Row> rows_;
	std::vector<MenuOrder::List> order_; // the same lists, for the arrow rules
	std::vector<size_t> lost_;
	std::vector<Id> before_; // the lists of the look before
	std::vector<std::string> panels_;
	std::span<const MenuPart::Part> parts_;
	std::vector<MenuView::Control> view_;
	MenuAsk::Question question_;
	std::vector<std::string> askedOver_; // the panels open as the question was asked
	Hand hand_;
	bool holds_ = false, values_ = false;

	MenuOrder::Memory memory_;
	std::map<Id, GridJump::Cell> cells_; // where each grid was left with the hand full
	struct Owner { const MenuPart::Part* part = nullptr; MenuPart::Keep keep = MenuPart::Keep::Panels; };
	std::map<Id, Owner> owners_;
	std::map<Id, Seen> seen_;
	Id recounted_ = 0; // the list whose rows were added to or taken from since the last look
	Id turning_ = 0;       // the list whose tab is opening
	bool refused_ = false; // a tab did not open, and no key was pressed since
	Cursor at_;
	Id heading_ = 0;   // the list the cursor was last said to be in
};
}
