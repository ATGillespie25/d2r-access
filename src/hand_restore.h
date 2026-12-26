#pragma once

#include "skill_cast_plan.h"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>

// Gives a hand back what it held before a skill key put its skill there, so that an aura returns.
// The game's Select takes a slot and not a skill, so only what stands in one of its slots can be
// put back. Pure: each update tells it what the hands hold, and it says which slot to select.
// docs/skill-hotkeys.md
namespace D2RAccess::HandRestore {
using SkillCastPlan::Hands;
using SkillCastPlan::NoSkill;
using NativeActions::Hand;

inline constexpr size_t Slots = 16; // the slot getter's own bound (docs/skill-bar.md)

// Policy, not game constants.
inline constexpr uint64_t BeginMs = 600;    // a cast whose blow has not begun by then was not taken
inline constexpr uint64_t AttemptMs = 1500; // nobody waits for this one, so a slow server gets longer
inline constexpr uint64_t LateMs = 3000;    // after "Refused" a hand may still change
inline constexpr uint64_t StrangeMs = 500;  // a hand must hold a third skill this long to be the player's own choice

struct Look {
	uint64_t now = 0;
	Hands hands;
	bool secondSet = false; // the weapon set in use: each has skills of its own in the hands
	bool may = false;       // the game may be asked: in play, alive, and no skill key's cast under way
	bool acting = false;    // the character is in the middle of a blow or a cast
	std::array<int, Slots> slots{};
};

enum class Step : uint8_t {
	None,
	Select, // the game is to be asked for `slot`
	Back,   // `hand` holds `skill` again
	Lost,   // `skill` cannot be put back into `hand`: what the key put there stays
	Kept,   // the player has chosen another skill for `hand` meanwhile: left alone
};
struct Answer { Step step = Step::None; Hand hand = Hand::Left; int skill = NoSkill, slot = -1; };

class Restore {
public:
	// The game was asked for `skill` with the hands as they were `before`. A hand that changes to it
	// from now on is owed what it held.
	void Asked(uint64_t now, bool secondSet, const Hands& before, int skill);
	// The game was given a cast of ours: nothing is put back before its blow is over.
	void Cast(uint64_t now);
	// What `hand` holds now is what the player wants there: an aura's key, the list of skills.
	void Keep(bool secondSet, Hand hand);
	// The player's own key put `skill` into a hand.
	void Chosen(bool secondSet, int skill);
	Answer Tick(const Look& look);
	// The hand is still to be given back what it held.
	bool Owes(bool secondSet, Hand hand) const { return debts_[secondSet][At(hand)].want != NoSkill; }
	bool Idle() const;
	void Clear() { *this = {}; }
private:
	struct Debt { int want = NoSkill, ours = NoSkill; uint64_t strange = 0; std::bitset<Slots> tried; };
	struct Request { bool active = false, secondSet = false; uint64_t since = 0; Hands before; int skill = NoSkill; };
	struct Attempt { bool active = false; Hand hand = Hand::Left; int slot = -1; uint64_t since = 0; Hands before; };
	static constexpr size_t At(Hand hand) { return hand == Hand::Left ? 0 : 1; }
	void Took(const Look& look);
	int SlotFor(const Look& look, const Debt& debt, Hand hand) const;

	std::array<std::array<Debt, 2>, 2> debts_{}; // by weapon set, by hand
	Request request_;
	Attempt attempt_;
	uint64_t castAt_ = 0;
	bool begun_ = false; // the blow of the last cast was seen
	// Which hand a slot went to, by weapon set. It is the hand of the skill that stood in it then: another
	// skill put there since goes where it was assigned.
	struct Goes { int skill = NoSkill; Hand hand = Hand::Left; };
	std::array<std::array<Goes, Slots>, 2> goes_{};
};
}
