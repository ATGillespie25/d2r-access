#pragma once

#include "skill_cast_plan.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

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
inline constexpr uint64_t RetryMs = 500;    // between two askings at least: what stood in the way needs a moment to pass
inline constexpr int Attempts = 3;          // to give one skill back, before it is given up
inline constexpr uint64_t LateMs = 3000;    // after "Refused" a hand may still change
inline constexpr uint64_t FastestMs = 200;  // an answer is waited for at least this long, however fast the last ones were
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
	// Every update, before anything is asked of the game: what the hands hold now.
	void See(uint64_t now, bool secondSet, const Hands& hands);
	// The game was asked for `skill` with the hands as they are. A hand that changes to it from now on is owed
	// what it held.
	void Asked(uint64_t now, bool secondSet, const Hands& hands, int skill);
	// The game would not even take what was asked for last, by Asked or by Step::Select. It is asked again later.
	void Unsent();
	// The game was given a cast of ours: nothing is put back before its blow is over.
	void Cast(uint64_t now);
	// What `hand` holds now is what the player wants there: an aura's key, the list of skills. What was asked for
	// and has not come yet is owed all the same.
	void Keep(bool secondSet, Hand hand);
	// The player's own key put `skill` into a hand.
	void Chosen(bool secondSet, int skill);
	Answer Tick(const Look& look);
	// The game was asked and the hands do not show it yet: what they show may be older than the asking.
	bool Unanswered() const;
	// The hand is still to be given back what it held, or may be about to lose it.
	bool Owes(bool secondSet, Hand hand) const;
	bool Idle() const;
	void Clear() { *this = {}; }
private:
	struct Debt {
		int want = NoSkill, ours = NoSkill;
		uint64_t strange = 0, next = 0; // when it is time to ask, or, all attempts spent, to give up
		int tries = 0, from = 0;        // how often it was asked for, and the slot to look from
	};
	// One Select of ours, by a key or, `back`, to give `hand` back its skill. They are answered in their order.
	struct Ask { int skill = NoSkill; bool secondSet = false, back = false; Hand hand = Hand::Left; int slot = -1; uint64_t since = 0; };
	static constexpr size_t At(Hand hand) { return hand == Hand::Left ? 0 : 1; }
	// How long an answer may still be on its way, by how long the last ones took.
	uint64_t Patience() const;
	bool Waited(const Ask& ask) const { return now_ - ask.since < Patience(); }
	void Took(const Ask& ask, Hand hand, int before);
	int SlotFor(const Look& look, const Debt& debt, Hand hand) const;

	std::array<std::array<Debt, 2>, 2> debts_{}; // by weapon set, by hand
	std::vector<Ask> asks_;                      // the oldest first
	std::array<Hands, 2> last_, before_;         // by weapon set: what the hands held, and what the last look found
	uint64_t now_ = 0, answer_ = 0;              // the last look, and how long an answer took
	uint64_t castAt_ = 0;
	bool begun_ = false; // the blow of the last cast was seen
	// Which hand a slot went to, by weapon set. It is the hand of the skill that stood in it then: another
	// skill put there since goes where it was assigned.
	struct Goes { int skill = NoSkill; Hand hand = Hand::Left; };
	std::array<std::array<Goes, Slots>, 2> goes_{};
};
}
