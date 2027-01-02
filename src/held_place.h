#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// Where the game has a unit, as against where it shows it. The game moves its units 25 times a second and shows them
// gliding in between: before it draws it puts a unit's real place aside and moves the unit along, up to a cell ahead, and
// before the next turn it puts the real place back. Our reads and orders come in between. An order made from the place
// shown gives the host a way that may not begin where it has the character, and then it doesn't move it at all
// (docs/collision-semantics.md#where-the-character-stands).
namespace D2RAccess::HeldPlace {
struct Fixed { // 16.16
	uint32_t x = 0, y = 0;
	bool operator==(const Fixed&) const = default;
};
// Checks the two functions the layout was read from. Without them the place shown is used for both.
void Initialize(const D2RL::PluginContext* context);
// For tests: as if Initialize had found the functions, or not.
void Know(bool known) noexcept;
// Which of the two to go by. One farther off than gliding takes a unit is not this moment's.
Fixed Choose(bool aside, Fixed held, Fixed shown) noexcept;
// The place of the unit with this path. False when the path can't be read.
bool Read(uintptr_t path, Fixed& place) noexcept;

// Puts a unit where the game has it, for an order, and then back where it was shown. UI thread only.
struct Stood { uintptr_t path = 0; Fixed shown, held; };
Stood Stand(uintptr_t unit) noexcept;
void Show(const Stood& stood) noexcept;
}
