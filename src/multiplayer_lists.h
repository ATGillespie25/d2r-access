#pragma once

#include "menu_part.h"
#include "multiplayer_window.h"

#include <cstdint>
#include <string>
#include <string_view>

// The multiplayer window as lists: on one tab the host's form, on the other finding a game, the games and what is told
// of the chosen one, and under both what else is there. A panel in front of it, the Direct Join form or a wait or a
// failure, is a menu of its own, entered afresh each time. A control no table names is still listed. Pure; what its
// stops say and do is multiplayer_part.h's. docs/multiplayer.md
namespace D2RAccess::MultiplayerLists {
bool OwnsWindow(std::string_view panel);
MenuPart::Layout ReadWindow(MenuPart::Controls controls, const MenuPart::Hand& hand);
bool OwnsFront(std::string_view panel);
MenuPart::Layout ReadFront(MenuPart::Controls controls, const MenuPart::Hand& hand);

// ---- the controls that do more than a click ----

inline constexpr std::string_view Host = "HostCreateButton", JoinSelected = "JoinSelectedButton",
	JoinDirect = "DirectJoinConfirmButton", JoinPassword = "JoinPasswordConfirmButton", MainTabs = "MainTabs", DetailsTabs = "DetailsTabs",
	Refresh = "RefreshButton", CopyAddress = "ExternalAddressCopyButton", DifficultyPrefix = "Difficulty",
	DifficultyMark = "DifficultySelector";
constexpr bool Joins(std::string_view name) { return name == JoinSelected || name == JoinDirect || name == JoinPassword; }

// A number with two small buttons is one stop, on the button that raises it.
bool Raises(std::string_view name);
std::string LowerOf(std::string_view raises); // the button beside it, by name
// Whether a panel in front is words to be read before its buttons, and not a form.
bool Tells(std::string_view front);

// ---- words ----

// A control's name without the word for its kind: "LanOnly" of "LanOnlyToggle".
std::string Stem(std::string_view name);
// What a control whose caption cannot be found is called: its own name taken apart, "LanOnlyToggle" as "Lan Only".
std::string Spelled(std::string_view name);
// A game's row without the columns that hold only a dash.
std::string Row(std::string_view words);
// "Normal • Vanilla • 3/8 Players" as "Normal, Vanilla": how many play was said with the row.
std::string Summary(std::string_view words);

// ---- the wait for a game ----

// A game asked for is answered by another panel or by the window closing. Until then the player is told, twice, that
// nothing has come; the loader's own panel for a wait has words of its own and is told of once.
class Wait {
public:
	// `front`: the panel in front as the game was asked for, empty for none.
	void Begin(std::string_view front, uint64_t now);
	void End() { *this = {}; }
	// True when "no answer yet" is due.
	bool Look(std::string_view front, uint64_t now);
private:
	uint64_t since_ = 0; // 0: nothing is waited for
	int said_ = 0;
	std::string front_;
};
}
