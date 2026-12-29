#pragma once

#include "native_actions.h"

#include <cstdint>

// From the press of a skill key to the moment its cast may go out: the slot's skill has to be in a
// hand first, because the game's cast commands carry no skill. Pure; docs/skill-hotkeys.md.
namespace D2RAccess::SkillCastPlan {
using NativeActions::Hand;

inline constexpr int NoSkill = -1; // an empty slot, or what cannot be read

struct Hands {
	int left = NoSkill, right = NoSkill;
	int& Of(Hand hand) { return hand == Hand::Left ? left : right; }
	int Of(Hand hand) const { return hand == Hand::Left ? left : right; }
	bool operator==(const Hands&) const = default;
};
constexpr Hand Other(Hand hand) { return hand == Hand::Left ? Hand::Right : Hand::Left; }

inline constexpr uint64_t HandMs = 500; // GUESS: a hand that has not changed by then was refused. One that did took 15 to 16 ms (MEASURED 2026-12-27, alone in the game)

enum class Step : uint8_t {
	Idle,
	Empty,   // nothing in the slot: over
	Select,  // the game is to be asked for the slot's skill, now and once
	Wait,    // asked; no hand holds it yet
	Ready,   // `hand` holds it: over
	Refused, // no hand did in time: over, and nothing may be cast
};
struct Answer {
	Step step = Step::Idle;
	Hand hand = Hand::Left;
	int skill = NoSkill;
	bool selected = false;    // Ready: it had to be put there
	uint64_t waited = 0;
	bool Over() const { return step == Step::Empty || step == Step::Ready || step == Step::Refused; }
};

class Plan {
public:
	void Begin(uint64_t now);
	// `skill`: what the slot holds in this look. Never one remembered: the weapon set changes it.
	// `unanswered`: the game was asked for something and has not shown it yet (HandRestore::Unanswered). The hands
	// may then be about to change, so one that holds the skill is not believed: the skill is asked for all the
	// same, after the other, and nothing is cast before both have come or their time is over.
	Answer Tick(uint64_t now, int skill, const Hands& hands, bool unanswered = false);
	void Cancel() { active_ = false; }
	bool Active() const { return active_; }
	const Hands& Before() const { return before_; } // when the game was asked
private:
	bool active_ = false, asked_ = false;
	uint64_t since_ = 0;
	int skill_ = NoSkill;
	Hands before_;
};
}
