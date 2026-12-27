#pragma once

#include "click_watch.h"
#include "hold_stack.h"
#include "skill_cast_plan.h"
#include "skill_press.h"

#include <array>
#include <cstdint>
#include <optional>
#include <utility>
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
inline constexpr uint64_t LeastHoldMs = 100; // no key is let go of sooner, though the game keeps a release until its cast has begun
inline constexpr uint64_t SettleMs = 1500;   // the hand has this long to be back once the last key is up and the character stands
inline constexpr uint64_t DryMs = 1000;      // standing about this long with no cast is a refusal, as ActOutcome::RefusedMs
inline constexpr uint64_t WatchMs = 8000;    // and so is no cast by then, whatever the character does (a walk up)

struct Now {
	uint64_t ms = 0;
	Hands hands;
	bool acting = false, still = false; // by the character's mode (GroundItemLayout)
	bool ours = true;   // nothing else has been given the character: what it does is the cast's
	uint64_t casts = 0; // how many skill orders the game has taken so far (cast_sign.h)
	bool paid = false;  // mana has fallen since the key pressed last went down
	bool gone = false;  // the enemy that press was for is dead or away
};

enum class Event : uint8_t {
	Release,   // the game is to be told that the key of `slot` came up
	Began,     // the character casts, `ms` after the press
	Refused,   // nothing tells of a cast; a key still down is released by an event of its own, before this one
	Missed,    // the same, but its enemy is gone: nothing to say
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
	// The game was told that the key of `slot` came up, before the player let go of it: another one goes down, and it
	// takes no second key.
	void Up(int slot, const Now& now);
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
	uint64_t released_ = 0, last_ = 0, moved_ = 0; // `moved_`: the character last walked or cast
};

// ---- a press the character is not free for ----

// The game drops an order given while the character is hit or still casting (docs/native-click-trial.md). So the press
// waits, one deep: the last thing asked for is the thing wanted.
class Line {
public:
	void Wait(const Play::HeldPress& key, uint64_t now) {
		if (!key_) since_ = now;
		key_ = key;
	}
	// The press, as its turn comes. After FreeMs it goes all the same, and the game judges it.
	std::optional<Play::HeldPress> Next(bool free, uint64_t now) {
		if (!key_ || (!free && now - since_ < SkillPress::FreeMs)) return std::nullopt;
		return std::exchange(key_, std::nullopt);
	}
	bool Waiting() const { return key_.has_value(); }
	void Clear() { key_.reset(); }
private:
	std::optional<Play::HeldPress> key_;
	uint64_t since_ = 0;
};

// ---- the game's own commands, for the log ----

using ClickWatch::IsCast;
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
