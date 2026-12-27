#pragma once

#include <utility>

// Escape while the list of skills is open: the game does not count the list among what Escape shuts, and opens
// the pause menu over it (docs/skill-hotkeys.md#assigning). So the whole press is kept from it, the key held on
// after the list has shut included, and the list is shut instead. Pure.
namespace D2RAccess::EscapeKey {
struct Verdict { bool keep = false, shut = false; };

class Keeper {
public:
	// One message of the key. `list`: the list is open and can be shut; `repeat`: the key was down already.
	Verdict Feed(bool list, bool down, bool repeat) {
		if (!down) return {std::exchange(kept_, false), false};
		if (repeat) return {kept_, false};
		kept_ = list;
		return {list, list};
	}
private:
	bool kept_ = false; // the press under way was kept from the game
};
}
