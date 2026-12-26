#include "skill_cast_plan.h"

#include "skill_facts.h"

namespace D2RAccess::SkillCastPlan {
void Plan::Begin(uint64_t now) {
	*this = {};
	active_ = true;
	since_ = now;
}

Answer Plan::Tick(uint64_t now, int skill, const Hands& hands) {
	if (!active_) return {};
	const auto end = [&](Step step, Hand hand, int what) {
		active_ = false;
		return Answer{step, hand, what, asked_, asked_ ? now - since_ : 0};
	};
	if (!asked_) {
		if (skill == NoSkill) return end(Step::Empty, Hand::Left, NoSkill);
		for (const Hand hand : {Hand::Left, Hand::Right})
			if (SkillFacts::Same(hands.Of(hand), skill)) return end(Step::Ready, hand, skill);
		asked_ = true;
		since_ = now;
		skill_ = skill;
		before_ = hands;
		return {Step::Select, Hand::Left, skill, true, 0};
	}
	// Whatever the slot holds by now, it was this skill the game was asked for. Neither hand held it
	// then, so a hand that does is the one that took it.
	for (const Hand hand : {Hand::Left, Hand::Right})
		if (SkillFacts::Same(hands.Of(hand), skill_)) return end(Step::Ready, hand, skill_);
	if (now - since_ >= HandMs) return end(Step::Refused, Hand::Left, skill_);
	return {Step::Wait, Hand::Left, skill_, true, now - since_};
}
}
