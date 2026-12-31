#pragma once

#include <cstdint>

// Whose focus is told. Pure.
namespace D2RAccess::CursorFirst {
struct Standing {
	bool engaged = false;  // the keyboard's cursor has the menus
	bool parts = false;    // and they go in a set order
	uintptr_t cursor = 0, focus = 0; // the control each is on, 0 for none
	bool behind = false;   // the multiplayer window is up, over the character list
	bool main = false;     // the focus is in the main menu, where the cursor lands a moment after the panels come
};
// Whether the game's focus is somewhere the player is not: the cursor is on its way to another control, which is named as
// it lands. "Browse Games" was cut by the character behind it, and "Create New" came after a character (2026-12-30).
constexpr bool Waits(const Standing& at) { return at.engaged && at.parts && at.focus && at.focus != at.cursor && (at.behind || at.main); }
}
