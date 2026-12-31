#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <string_view>
#include <utility>

// The main menu's panels come one after another, and the character list is the last. MainMenuLoadingPanel is open for as
// long as it is on its way: 1.25 s after a game (MEASURED 2026-12-29), 4 to 9 s in a slow run, and it closed within the
// millisecond the list opened in, each time (2026-12-30). Until then the cursor waits instead of landing on a link, so
// that Enter begins with the character that was named. Pure. docs/keyboard-play.md#the-main-menu-arrives-in-parts
namespace D2RAccess::MenuArrival {
inline constexpr std::string_view LoadingPanel = "MainMenuLoadingPanel";
// What the main menu shows before the character list, or the screen that makes a character, stands beside it.
inline constexpr std::string_view Shell[] = {"MainMenuPanel", "MainMenuButtonRibbon", "MainMenuLinks", LoadingPanel};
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

// `open`: the open panels by name (PanelState). The game loads the rest of the menu.
constexpr bool Loads(const auto& open) { return std::ranges::find(open, LoadingPanel) != std::ranges::end(open); }

// Policy: how often a menu still arriving is looked at, so the cursor is on the list before a key can follow its name.
inline constexpr uint64_t LookMs = 50;

class Wait {
public:
	// True while the cursor is to wait. `moved`: a key of the player's has already placed it in this menu, and not in
	// one that has closed since.
	constexpr bool Feed(std::string_view menu, bool loads, bool moved) {
		if (!Partial(menu)) { *this = {}; return false; }
		waiting_ = loads && !moved && !over_;
		return waiting_;
	}
	// An arrow asks where the cursor is: it lands now, and stays when the list comes.
	constexpr bool End() { over_ = over_ || waiting_; return std::exchange(waiting_, false); }
private:
	bool waiting_ = false, over_ = false;
};
}
