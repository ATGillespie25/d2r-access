#pragma once

#include "patience.h"

#include <cstdint>

namespace D2RL { struct PluginContext; }
namespace D2RAccess::KeyBindings { struct Context; }

// Answers for the keys that open a screen of the game where the game opens none, as beside a shop: its own (the inventory,
// the skill tree and so on) go past the mod, and the mod's Alt+C and Alt+Q click a button of the HUD's. UI thread.
// docs/menus.md#a-screen-that-does-not-open
namespace D2RAccess::ScreenKeys {
// Nothing tells that the game has had a key and does nothing with it. In some 900 presses in test games the message that a
// screen opens or shuts came within 28 ms, in the same update or the next (2026-12-31).
inline constexpr int AnswerUpdates = 3;
inline constexpr uint64_t AnswerMs = 100;

struct Look {
	bool menu = false;    // one of the game's menus is up
	bool pressed = false; // such a key went down, or the button was clicked
	unsigned panels = 0;  // PanelState::Changes
};
class Watch {
public:
	// Once an update. True when a key has had its time and no panel opened or shut for it.
	bool Next(const Look& look, uint64_t now);
private:
	unsigned panels_ = 0;
	bool waiting_ = false;
	Patience patience_{AnswerUpdates, AnswerMs};
};

// Whether one is open that the character screen and the quest log don't open beside: a townsperson's choices, the stash or
// a shop (SEEN in a test game, 2026-12-31). A click for them would only take the pointer off what it is on.
bool KeepsOthersOut();
// The HUD's button for a screen was clicked.
void Clicked();
// `heard`: the player is at the game, and no text has the keys.
void Tick(const D2RL::PluginContext* context, const KeyBindings::Context& keys, bool heard, uint64_t now);
void Reset() noexcept;
}
