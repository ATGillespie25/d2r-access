#include "hand_restore.h"

#include "skill_facts.h"

#include <algorithm>

namespace D2RAccess::HandRestore {
using SkillFacts::Same;

uint64_t Restore::Patience() const { return answer_ ? std::clamp(3 * answer_, FastestMs, AttemptMs) : AttemptMs; }

bool Restore::Unanswered() const { return std::ranges::any_of(asks_, [this](const Ask& ask) { return Waited(ask); }); }

bool Restore::Owes(bool secondSet, Hand hand) const {
	if (debts_[secondSet][At(hand)].want != NoSkill) return true;
	return std::ranges::any_of(asks_, [&](const Ask& ask) {
		if (!Waited(ask)) return false;
		// Where a key's skill goes is not known before it is there.
		return !ask.back || ask.hand == hand || !Same(goes_[ask.secondSet][static_cast<size_t>(ask.slot)].skill, ask.skill);
	});
}

// A hand that changed to a skill of ours owes what it held `before`.
void Restore::Took(const Ask& ask, Hand hand, int before) {
	if (ask.back) goes_[ask.secondSet][static_cast<size_t>(ask.slot)] = {ask.skill, hand};
	if (ask.back && hand != ask.hand) {
		// The slot was the wrong one, not the moment: that is no attempt spent, and the next one need not wait.
		Debt& meant = debts_[ask.secondSet][At(ask.hand)];
		meant.next = 0;
		meant.tries = std::max(0, meant.tries - 1);
	}
	Debt& debt = debts_[ask.secondSet][At(hand)];
	if (ask.back && Same(debt.want, ask.skill)) return; // given back
	// The first of several keys knows what the player had there; the later ones found the key's skill.
	if (debt.want == NoSkill || !Same(before, debt.ours)) debt.want = before;
	debt.ours = ask.skill;
	debt.strange = 0;
	debt.next = 0;
	debt.tries = debt.from = 0;
	if (Same(debt.want, debt.ours)) debt = {};
}

void Restore::See(uint64_t now, bool secondSet, const Hands& hands) {
	now_ = now;
	std::erase_if(asks_, [&](const Ask& ask) { return now - ask.since >= (ask.back ? AttemptMs : LateMs); });
	// Hands that cannot be read say nothing.
	if (hands.left == NoSkill && hands.right == NoSkill) return;
	auto answered = asks_.begin(); // both hands may have changed since the last look, by one ask each
	for (const Hand hand : {Hand::Left, Hand::Right}) {
		int& last = last_[secondSet].Of(hand);
		int& seen = before_[secondSet].Of(hand);
		const int holds = hands.Of(hand);
		if (holds == NoSkill) continue;
		const auto ask = Same(holds, last) ? asks_.end()
			: std::ranges::find_if(asks_, [&](const Ask& one) { return one.secondSet == secondSet && Same(one.skill, holds); });
		if (ask != asks_.end()) {
			answer_ = std::max(now - ask->since, answer_ * 3 / 4);
			Took(*ask, hand, last == NoSkill ? seen : last);
			answered = std::max(answered, ask + 1);
			last = holds;
		} else if (last == NoSkill || Same(holds, seen)) last = holds; // the hands and the weapon set may not change in the same update
		seen = holds;
	}
	// The game answers in order: those before it were refused, or came and went between two looks.
	asks_.erase(asks_.begin(), answered);
	// With nothing before it still to come, one whose skill is there already changes nothing.
	for (auto ask = asks_.begin(); ask != asks_.end();) {
		if (!Waited(*ask)) { ++ask; continue; }
		const bool there = ask->back ? Same(hands.Of(ask->hand), ask->skill) : Same(hands.left, ask->skill) || Same(hands.right, ask->skill);
		if (ask->secondSet != secondSet || !there) break;
		ask = asks_.erase(ask);
	}
}

void Restore::Asked(uint64_t now, bool secondSet, const Hands& hands, int skill) {
	See(now, secondSet, hands);
	asks_.push_back({.skill = skill, .secondSet = secondSet, .since = now});
}

void Restore::Unsent() {
	if (asks_.empty()) return;
	const Ask ask = asks_.back();
	asks_.pop_back();
	if (!ask.back) return;
	Debt& debt = debts_[ask.secondSet][At(ask.hand)];
	debt.from = ask.slot;
	debt.next = ask.since + RetryMs;
}

void Restore::Cast(uint64_t now) {
	castAt_ = now;
	begun_ = false;
}

void Restore::Keep(bool secondSet, Hand hand) { debts_[secondSet][At(hand)] = {}; }

void Restore::Chosen(bool secondSet, int skill) {
	for (const Hand hand : {Hand::Left, Hand::Right})
		if (Same(debts_[secondSet][At(hand)].ours, skill)) Keep(secondSet, hand);
	std::erase_if(asks_, [&](const Ask& ask) { return ask.secondSet == secondSet && Same(ask.skill, skill); });
}

bool Restore::Idle() const {
	if (!asks_.empty()) return false;
	for (const auto& set : debts_) for (const Debt& debt : set) if (debt.want != NoSkill) return false;
	return true;
}

int Restore::SlotFor(const Look& look, const Debt& debt, Hand hand) const {
	int found = -1;
	for (size_t step = 0; step < Slots; ++step) {
		const size_t slot = (static_cast<size_t>(debt.from) + step) % Slots;
		const Goes& goes = goes_[look.secondSet][slot];
		const bool known = Same(goes.skill, debt.want);
		if (!Same(look.slots[slot], debt.want) || (known && goes.hand != hand)) continue;
		if (known) return static_cast<int>(slot);
		if (found < 0) found = static_cast<int>(slot);
	}
	return found;
}

Answer Restore::Tick(const Look& look) {
	See(look.now, look.secondSet, look.hands);
	if (look.hands.left == NoSkill && look.hands.right == NoSkill) return {};
	if (castAt_) {
		if (look.acting) begun_ = true;
		else if (begun_ || look.now - castAt_ >= BeginMs) castAt_ = 0;
	}
	auto& debts = debts_[look.secondSet];
	const bool unanswered = Unanswered();
	for (const Hand hand : {Hand::Right, Hand::Left}) {
		Debt& debt = debts[At(hand)];
		if (debt.want == NoSkill) continue;
		const int holds = look.hands.Of(hand), want = debt.want;
		// While a key's skill is on its way the hand may pass through the old one, by a step back asked for before.
		if (Same(holds, want)) {
			if (unanswered) continue;
			debt = {};
			return {Step::Back, hand, want};
		}
		if (holds == NoSkill || Same(holds, debt.ours)) { debt.strange = 0; continue; }
		// Not at once: the hands and the weapon set may not change in the same update.
		if (!debt.strange) debt.strange = look.now;
		else if (look.now - debt.strange >= StrangeMs) { Keep(look.secondSet, hand); return {Step::Kept, hand, holds}; }
	}
	if (!look.may || look.acting || castAt_ || unanswered) return {};
	for (const Hand hand : {Hand::Right, Hand::Left}) {
		Debt& debt = debts[At(hand)];
		if (debt.want == NoSkill || debt.strange || look.now < debt.next) continue;
		const int slot = debt.tries < Attempts ? SlotFor(look, debt, hand) : -1;
		if (slot < 0) {
			const int want = debt.want;
			debt = {};
			return {Step::Lost, hand, want};
		}
		debt.from = (slot + 1) % static_cast<int>(Slots);
		debt.next = look.now + (++debt.tries < Attempts ? std::max(Patience(), RetryMs) : AttemptMs);
		asks_.push_back({.skill = debt.want, .secondSet = look.secondSet, .back = true, .hand = hand, .slot = slot, .since = look.now});
		return {Step::Select, hand, debt.want, slot};
	}
	return {};
}
}
