#include "hand_restore.h"

#include "skill_facts.h"

namespace D2RAccess::HandRestore {
using SkillCastPlan::Other;
using SkillFacts::Same;

void Restore::Asked(uint64_t now, bool secondSet, const Hands& before, int skill) {
	// The hands as an attempt of our own found them are not what the player had there.
	attempt_.active = false;
	request_ = {true, secondSet, now, before, skill};
}

void Restore::Cast(uint64_t now) {
	castAt_ = now;
	begun_ = false;
}

void Restore::Keep(bool secondSet, Hand hand) {
	debts_[secondSet][At(hand)] = {};
	if (attempt_.active && attempt_.hand == hand) attempt_.active = false;
	if (request_.secondSet == secondSet) request_.active = false;
}

void Restore::Chosen(bool secondSet, int skill) {
	for (const Hand hand : {Hand::Left, Hand::Right})
		if (Same(debts_[secondSet][At(hand)].ours, skill)) Keep(secondSet, hand);
}

bool Restore::Idle() const {
	if (request_.active) return false;
	for (const auto& set : debts_) for (const Debt& debt : set) if (debt.want != NoSkill) return false;
	return true;
}

// A hand that changed to the skill the game was last asked for owes what it held.
void Restore::Took(const Look& look) {
	if (!request_.active || request_.secondSet != look.secondSet) return;
	for (const Hand hand : {Hand::Left, Hand::Right}) {
		const int before = request_.before.Of(hand);
		if (!Same(look.hands.Of(hand), request_.skill) || Same(before, request_.skill)) continue;
		Debt& debt = debts_[look.secondSet][At(hand)];
		// The first of several keys knows what the player had there; the later ones found the key's skill.
		if (debt.want == NoSkill || !Same(before, debt.ours)) debt.want = before;
		debt.ours = request_.skill;
		debt.strange = 0;
		debt.tried.reset();
		if (Same(debt.want, debt.ours)) debt = {};
		request_.active = false;
		return;
	}
	if (look.now - request_.since >= LateMs) request_.active = false;
}

int Restore::SlotFor(const Look& look, const Debt& debt, Hand hand) const {
	const uint8_t here = static_cast<uint8_t>(At(hand) + 1);
	int found = -1;
	for (size_t slot = 0; slot < Slots; ++slot) {
		const uint8_t goes = goes_[look.secondSet][slot];
		if (!Same(look.slots[slot], debt.want) || debt.tried[slot] || (goes && goes != here)) continue;
		if (goes == here) return static_cast<int>(slot);
		if (found < 0) found = static_cast<int>(slot);
	}
	return found;
}

Answer Restore::Tick(const Look& look) {
	// Hands that cannot be read say nothing.
	if (look.hands.left == NoSkill && look.hands.right == NoSkill) return {};
	Took(look);
	if (castAt_) {
		if (look.acting) begun_ = true;
		else if (begun_ || look.now - castAt_ >= BeginMs) castAt_ = 0;
	}
	auto& debts = debts_[look.secondSet];
	// A slot that went to the other hand: it is known now, and that hand is owed what it lost.
	if (attempt_.active) {
		const Hand other = Other(attempt_.hand);
		const int want = debts[At(attempt_.hand)].want;
		if (Same(look.hands.Of(attempt_.hand), want)) {
			goes_[look.secondSet][static_cast<size_t>(attempt_.slot)] = static_cast<uint8_t>(At(attempt_.hand) + 1);
			attempt_.active = false;
		} else if (Same(look.hands.Of(other), want) && !Same(attempt_.before.Of(other), want)) {
			goes_[look.secondSet][static_cast<size_t>(attempt_.slot)] = static_cast<uint8_t>(At(other) + 1);
			Debt& moved = debts[At(other)];
			if (moved.want == NoSkill) moved.want = attempt_.before.Of(other);
			moved.ours = want;
			moved.strange = 0;
			moved.tried.reset();
			if (Same(moved.want, want)) moved = {};
			attempt_.active = false;
		} else if (look.now - attempt_.since >= AttemptMs) attempt_.active = false;
	}
	for (const Hand hand : {Hand::Right, Hand::Left}) {
		Debt& debt = debts[At(hand)];
		if (debt.want == NoSkill) continue;
		const int holds = look.hands.Of(hand), want = debt.want;
		// While a key's skill is on its way the hand may pass through the old one, by a step back asked for before.
		if (Same(holds, want)) {
			if (request_.active) continue;
			debt = {};
			return {Step::Back, hand, want};
		}
		if (holds == NoSkill || Same(holds, debt.ours)) { debt.strange = 0; continue; }
		// Not at once: the hands and the weapon set may not change in the same update.
		if (!debt.strange) debt.strange = look.now;
		else if (look.now - debt.strange >= StrangeMs) { Keep(look.secondSet, hand); return {Step::Kept, hand, holds}; }
	}
	if (!look.may || look.acting || castAt_ || attempt_.active || request_.active) return {};
	for (const Hand hand : {Hand::Right, Hand::Left}) {
		Debt& debt = debts[At(hand)];
		if (debt.want == NoSkill || debt.strange) continue;
		const int slot = SlotFor(look, debt, hand);
		if (slot < 0) {
			const int want = debt.want;
			debt = {};
			return {Step::Lost, hand, want};
		}
		debt.tried.set(static_cast<size_t>(slot));
		attempt_ = {true, hand, slot, look.now, look.hands};
		return {Step::Select, hand, debt.want, slot};
	}
	return {};
}
}
