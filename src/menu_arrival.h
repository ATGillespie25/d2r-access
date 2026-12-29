#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string_view>
#include <utility>

// The main menu's panels come one after another, and the character list can be the last: 0.05 s behind the links at a
// start, 1.25 s after a game (MEASURED 2026-12-29). Until it is there the cursor waits instead of landing on a link,
// so that Enter begins with the character that was named. Pure. docs/keyboard-play.md#the-main-menu-arrives-in-parts
namespace D2RAccess::MenuArrival {
// What the main menu shows before the character list, or the screen that makes a character, stands beside it.
inline constexpr std::string_view Shell[] = {"MainMenuPanel", "MainMenuButtonRibbon", "MainMenuLinks", "MainMenuLoadingPanel"};
constexpr bool InShell(std::string_view panel) { return std::ranges::find(Shell, panel) != std::end(Shell); }

// `menu`: the visible panels by name, each followed by a space (MenuCursorService::Menu).
constexpr bool Partial(std::string_view menu) {
	bool any = false;
	while (!menu.empty()) {
		const size_t end = std::min(menu.find(' '), menu.size());
		if (!InShell(menu.substr(0, end))) return false;
		any = true;
		menu.remove_prefix(std::min(end + 1, menu.size()));
	}
	return any;
}

// Policy: past this the list is not coming, and the cursor lands on what there is. Over twice the longest measured.
inline constexpr uint64_t MostMs = 3000;
// Policy: how often a menu still arriving is looked at, so the cursor is on the list before a key can follow its name.
inline constexpr uint64_t LookMs = 50;

class Wait {
public:
	// True while the cursor is to wait. `moved`: a key of the player's has already placed it.
	constexpr bool Feed(uint64_t now, std::string_view menu, bool moved) {
		if (!Partial(menu)) { *this = {}; return false; }
		if (moved) over_ = true;
		if (!since_) since_ = now ? now : 1;
		if (now - since_ >= MostMs) over_ = true;
		return !over_;
	}
	// An arrow asks where the cursor is: it lands now, and stays when the list comes.
	constexpr bool End() { return since_ && !std::exchange(over_, true); }
private:
	uint64_t since_ = 0;
	bool over_ = false;
};
}
