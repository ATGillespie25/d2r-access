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
// The texts of a page of a game's details as one. `headed`: the first two are the headings of a table, and where the page
// holds that pair again, it is left out.
std::string Page(const std::vector<std::string>& texts, bool headed);
// "Normal • Vanilla • 3/8 Players" as "Normal, Vanilla": how many play was said with the row.
std::string Summary(std::string_view words);

// A caption without the tooltip the loader draws into its end, "Unlisted, Do not show this game in the game browser." as
// "Unlisted". The caption itself when it does not end so.
std::string WithoutHint(std::string_view caption, std::string_view hint);
// What pressing a number's button comes to: at its highest or lowest the number is said again, and it is only
// unavailable when it goes neither way.
enum class Number : uint8_t { Steps, Stays, Off };
constexpr Number Pressed(bool wanted, bool other) { return wanted ? Number::Steps : other ? Number::Stays : Number::Off; }

// ---- the wait for a game ----

// A game asked for is answered by another panel, the loader's own wait included, or by the window closing. The player is
// told once that neither has come.
class Wait {
public:
	// `front`: the panel in front as the game was asked for, empty for none.
	void Begin(std::string_view front, uint64_t now);
	void End() { *this = {}; }
	// True when "no answer yet" is due.
	bool Look(std::string_view front, uint64_t now);
	bool Waiting() const { return since_ != 0; }
private:
	uint64_t since_ = 0; // 0: nothing is waited for
	std::string front_;
};
}
