#pragma once

#include <cstdint>

// F by way of the game's own click, a trial (docs/native-click-trial.md): when the button comes up again, and
// what is to be seen of a click between its press and the use it ends in. Pure.
namespace D2RAccess::ClickWatch {
// ---- the game's commands ----

// Those that use a thing: loot a corpse, take an item, trade, talk, take a tile, use an object (docs/keyboard-actions.md).
constexpr bool IsUse(uint32_t op) { return op == 0x13 || op == 0x16 || op == 0x2B || op == 0x2F || op == 0x40 || op == 0x41; }
// The commands that use a skill, 0x05 to 0x11 (battle/skill_cast.h).
constexpr bool IsCast(uint32_t op) { return op >= 0x05 && op <= 0x11; }
// Whether command (op, a, b) is what a click on the unit was for. A skill may go to the enemy's cell instead of to it,
// and a barrel may be struck.
constexpr bool Answers(uint32_t op, int32_t a, int32_t b, uint32_t type, uint32_t id, bool enemy) {
	if (enemy) return IsCast(op);
	return (IsUse(op) || IsCast(op)) && static_cast<uint32_t>(a) == type && static_cast<uint32_t>(b) == id;
}

// ---- one click ----

// Policy, not game constants.
inline constexpr uint64_t HoldMs = 50;       // how long the button is down, as a quick click of a hand; at least one frame must pass
inline constexpr uint64_t DropMs = 150;      // nothing sent and nothing still to be sent for this long: the game let the click go
inline constexpr uint64_t StuckMs = 1500;    // the character stands this long with the use still to come
inline constexpr uint64_t LongestMs = 10000; // and no walk across a screen takes longer than this

enum class Pending : uint8_t { None, Ours, Other }; // what the game is still to use when the character gets there
struct Sight {
	uint64_t ms = 0;
	bool sent = false;  // the game gave the command the click was for
	Pending pending = Pending::None;
	bool still = false; // the character stands
};
enum class Event : uint8_t {
	Nothing,
	Sent,     // the use or the blow left: what comes of it is ActWatch's
	Dropped,  // the game does nothing with the click, or gave the walk up
	Stuck,    // the walk goes nowhere
	TookOver, // the game is on its way to something else, by a click that is not ours
};

class Watch {
public:
	// The button went down. Again, on the way to the same thing: the wait begins anew.
	void Press(uint64_t ms);
	Event Tick(const Sight& sight);
	// The button is due to come up. Told until LetUp.
	bool DueUp(uint64_t ms) const { return down_ && ms - pressed_ >= HoldMs; }
	void LetUp() { down_ = false; }
	bool Down() const { return down_; }
	// The click is not over: neither its use was sent nor was it given up.
	bool Active() const { return active_; }
	bool Walked() const { return walked_; } // it was seen on the way
	uint64_t Since(uint64_t ms) const { return ms - pressed_; }
	// Nothing more is waited for; a button still down has to come up all the same.
	void Stop() { active_ = false; }
	void Clear() { *this = {}; }
private:
	bool down_ = false, active_ = false, walked_ = false;
	uint64_t pressed_ = 0, last_ = 0, idle_ = 0, stood_ = 0;
};
}
