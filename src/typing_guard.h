#pragma once

#include <D2RLPlugin/input.h>

#include <optional>

namespace D2RL { struct PluginContext; }

// Whether the player is typing a line of chat, which Enter opens in play and over the open bag, or, in play, in any box the
// game says it is editing. Every key that acts on the world asks here, the arrows keyboard_service
// polls included, so that a sentence never walks or attacks. A box of text in a menu is
// KeyboardMenu::Typing's. docs/keyboard-keys.md#while-a-text-is-typed
namespace D2RAccess::TypingGuard {
struct Signs {
	bool open = false;  // the game's messages say the chat panel is open
	bool shown = false; // the panel is visible
	bool box = false;   // so is the box in it
	std::optional<bool> editing; // the game's own record of the box it edits; empty when unreadable
	bool operator==(const Signs&) const = default;
};
// Chat needs all three of its signs, and what cannot be read counts as not typing: none of them
// is proven in a live game, and a sign that sticks must not leave the player without keys.
bool Typing(const Signs& signs);

// Looks once an update, before any key is acted on. Logs each change of the signs once. UI thread.
void Sample(const D2RL::PluginContext* context, bool inPlay);
// As of the last Sample. Any thread.
bool Active();
// Whether a key pressed with this modifier belongs to a text, in play or in a menu. For the
// services with a bare key of their own. Any thread.
bool Takes(D2RL::Input::Modifier modifier);
// A key the loader passed on though the player is typing. The first of each text is logged: the
// SDK says there are none while chat is up, and this shows whether that is so. Any thread.
void Stopped(const char* key);
void Reset();
}
