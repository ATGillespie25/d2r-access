#pragma once

#include "play_command.h"
#include "collision_world.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>

// Which of the keys held down has the character: the one pressed last. When it comes up, the one
// pressed before it that is still down has it again. Pure; it never allocates.
namespace D2RAccess::Play {
struct HeldPress {
	Command command = Command::None;
	bool inPlace = false; // Shift was down with it: no step is walked for it
	// The direction held as it was pressed: the key for away, and the world way of the arrows, zero for none.
	// The cast may go out only after they came up again.
	bool away = false;
	CollisionWorld::Position arrow{};
	bool Pointed() const { return away || arrow.x != 0 || arrow.y != 0; }
	bool operator==(const HeldPress& other) const {
		return command == other.command && inPlace == other.inPlace && away == other.away && arrow.x == other.arrow.x && arrow.y == other.arrow.y;
	}
};

class HoldStack {
public:
	void Press(HeldPress press) {
		if (!IsHold(press.command)) return;
		Release(press.command);
		held_[count_++] = press;
	}
	void Release(Command command) {
		const auto end = held_.begin() + static_cast<std::ptrdiff_t>(count_);
		const auto kept = std::remove_if(held_.begin(), end, [command](const HeldPress& press) { return press.command == command; });
		count_ = static_cast<size_t>(kept - held_.begin());
	}
	std::optional<HeldPress> Top() const { return count_ ? std::optional(held_[count_ - 1]) : std::nullopt; }
	void Clear() { count_ = 0; }

private:
	std::array<HeldPress, std::size(Holds)> held_{};
	size_t count_ = 0;
};
}
