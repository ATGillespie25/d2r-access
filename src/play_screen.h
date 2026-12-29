#pragma once

#include <string_view>

namespace D2RAccess::PlayScreen {
enum class State { Playing, Inactive, Unavailable, Dialogue, Paused };
// UI thread only. From the panels the messages opened and the game shows, not from preloaded panels' visibility.
State Inspect(bool foreground);
// A panel that is a menu by its name, whether or not the controller's menu
// switcher came up with it: in keyboard mode the game opens none (MEASURED
// 2026-09-27, docs/keyboard-play.md).
bool MenuPanel(std::string_view name);

// The one gate for the controls that act on the world -- the walks, the
// route and the level scanner: the game has focus and no menu, dialogue
// or pause screen is up. In a menu the stick and its clicks belong to the
// menu. The user, 2026-09-21: "that will save us a lot of trouble for future
// context gates." UI thread only.
// Within an Update it is asked of the game once, so that all of one update act on the same answer.
bool InPlay();
// One UI update, from its construction to its end. One at a time.
class Update {
public:
	Update();
	~Update();
	Update(const Update&) = delete;
	Update& operator=(const Update&) = delete;
};
// Something in this update may have opened or closed a panel: the next InPlay asks the game again.
void AskAgain();
// The game's loading screen is up: another area, or a game being entered. InPlay holds meanwhile. UI thread only.
bool Loading();
}
