#pragma once

#include "hold_stack.h"
#include "skill_cast_plan.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

// The skill keys by way of the game's own quick cast, a trial (docs/native-click-trial.md): which presses go
// there, when the game is told that a key came up, and what is to be seen of a cast. Pure.
namespace D2RAccess::QuickCastKeys {
using SkillCastPlan::Hands;
using SkillCastPlan::NoSkill;

// ---- which way a press goes ----

struct Route {
	bool quick = false;  // the game's quick cast; else the keys as they are without the trial
	bool enemy = false;  // it is aimed at the enemy the attack rules choose
	const char* why = ""; // for the log, when it is not quick
};
Route Choose(int skill, const Play::HeldPress& key);

// ---- the keys held down for the game ----

// Policy, not game constants.
inline constexpr uint64_t LeastHoldMs = 100; // the cast leaves on a frame after the press: no key is let go of sooner
inline constexpr uint64_t SettleMs = 1500;   // the hand has this long to be back after the last key came up
inline constexpr uint64_t DryMs = 1000;      // standing about this long with no cast is a refusal, as ActOutcome::RefusedMs
inline constexpr uint64_t WatchMs = 8000;    // and so is no cast by then, whatever the character does (a walk up)

struct Now {
	uint64_t ms = 0;
	Hands hands;
	bool acting = false, still = false; // by the character's mode (GroundItemLayout)
	bool ours = true;   // nothing else has been given the character: what it does is the cast's
	uint64_t casts = 0; // how many skill commands the game has issued so far
};

enum class Event : uint8_t {
	Release,   // the game is to be told that the key of `slot` came up
	Began,     // the character casts, `ms` after the press
	Refused,   // no cast shows; a key still down is released by an event of its own, before this one
	Back,      // the hands hold what they held before the first press, `ms` after the last release
	Kept,      // they do not
	Unchanged, // they never held another skill
};
struct Told { Event event = Event::Release; int slot = -1, skill = NoSkill; uint64_t ms = 0; };

class Keys {
public:
	// The game was told that the key of `slot` went down.
	void Press(int slot, int skill, const Now& now);
	// `held`: which keys the player still holds. What is to be done, or told of, in order.
	std::vector<Told> Tick(const Now& now, const std::array<bool, Play::SkillSlots>& held);
	// Whatever the player holds, every key is over: Tick releases them. False when there was none left to end.
	bool LetGo();
	bool Down() const;
	bool Down(int slot) const { return keys_[static_cast<size_t>(slot)].down; }
	// A key is down or the hands are not back yet: nothing else may select a skill.
	bool Busy() const { return Down() || settling_; }
	bool Watching() const { return watch_.on; }
	void Clear() { *this = {}; }
private:
	struct Key { bool down = false, over = false; int skill = NoSkill; uint64_t since = 0; };
	// `stale`: the character was still in an earlier cast as the key went down, so its casting proves nothing.
	struct Watch { bool on = false, began = false, stale = false; int slot = -1, skill = NoSkill; uint64_t since = 0, dry = 0, casts = 0; };
	void Release(int slot, uint64_t now, std::vector<Told>& told);

	std::array<Key, Play::SkillSlots> keys_{};
	Watch watch_; // of the press made last
	Hands before_;
	bool settling_ = false, changed_ = false;
	uint64_t released_ = 0, last_ = 0;
};

// ---- the game's own commands, for the log ----

// The commands that use a skill, 0x05 to 0x11 (docs/keyboard-actions.md, battle/skill_cast.h).
constexpr bool IsCast(uint32_t op) { return op >= 0x05 && op <= 0x11; }
// Whether a command of the game's is worth a line of its own: each skill or use, but the same one repeated only
// `RepeatMs` apart. Walking to a place is not: it is given many times a second.
class CommandTrace {
public:
	static constexpr uint64_t RepeatMs = 250;
	bool Due(uint32_t op, int32_t a, int32_t b, uint64_t now);
private:
	uint32_t op_ = 0;
	int32_t a_ = 0, b_ = 0;
	uint64_t at_ = 0;
};
}
