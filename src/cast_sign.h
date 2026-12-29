#pragma once

#include "ground_item_layout.h"

#include <cstdint>
#include <optional>

// Whether a cast or a blow really began, and how long it takes. The character's mode is a poor witness by itself: the
// game shows it for as little as one update of a cast that takes half a second, and now and then for none
// (docs/skill-hotkeys.md#how-a-cast-is-known). Pure.
namespace D2RAccess::CastSign {
// The commands that use a skill, by number: those on which the game's command function raises its own count.
constexpr bool IsSkillOrder(uint32_t op) { return (op >= 0x05 && op <= 0x12) || op == 0x2D; }

// What is read of the character right before and right after a command is given.
struct Around { std::optional<int> count; uint32_t mode = 0; };
// Whether the game took the order. It raises its count of them only for one it begins and sends on.
constexpr bool Taken(const Around& before, const Around& after) {
	if (before.count && after.count && *before.count != *after.count) return true;
	return !GroundItemLayout::Acts(before.mode) && GroundItemLayout::Acts(after.mode);
}

// An animation as the game keeps it, with 8 bits of fraction: frames in all, and how many go by in a step.
struct Animation { int frame = 0, frames = 0, speed = 0; bool sequence = false; };
inline constexpr uint64_t StepMs = 40;      // READ (docs/skill-hotkeys.md): the game's logic runs at 25 steps a second. MEASURED 2026-12-27: a cast of 13 steps came again after 500 to 517 ms
inline constexpr uint64_t LongestMs = 1500; // GUESS: anything longer is a misreading, and no key waits for it
// 0 for one that makes no sense. The game calls an animation over one step before its last frame is passed (0x34D650);
// how it ends a sequence isn't known, so that keeps the step: an order too early is lost, one a step late is not.
constexpr uint64_t LengthMs(const Animation& animation) {
	if (animation.speed <= 0 || animation.frames <= animation.frame) return 0;
	const uint64_t left = static_cast<uint64_t>(animation.frames - animation.frame), speed = static_cast<uint64_t>(animation.speed);
	uint64_t steps = (left + speed - 1) / speed;
	if (!animation.sequence && steps > 1) --steps;
	const uint64_t length = steps * StepMs;
	return length <= LongestMs ? length : 0;
}

// Mana that falls is the second witness. It comes from the server, so it tells of a cast the client's own state no
// longer shows; it rises by itself all the while, so each look is held against the last.
class Mana {
public:
	void Start(std::optional<int> now) { last_ = now; fell_ = false; }
	bool Fell(std::optional<int> now) {
		if (now && last_ && *now < *last_) fell_ = true;
		if (now) last_ = now;
		return fell_;
	}
private:
	std::optional<int> last_;
	bool fell_ = false;
};
}
