#include "skill_assign.h"

#include "skill_facts.h"

#include <algorithm>
#include <cstddef>

namespace D2RAccess::SkillAssign {
std::vector<Change> Watch::Look(const std::optional<Table>& slots, bool secondSet) {
	std::vector<Change> changes;
	if (!slots) return changes;
	if (known_ && secondSet == secondSet_) {
		for (int slot = 0; slot < Slots; ++slot) {
			const int before = (*known_)[static_cast<size_t>(slot)], now = (*slots)[static_cast<size_t>(slot)];
			// A tome read up and a scroll in its place are the same Town Portal.
			if (!SkillFacts::Same(before, now)) changes.push_back({slot, now, before});
		}
		std::ranges::stable_partition(changes, [](const Change& change) { return change.skill != NoSkill; });
	}
	known_ = slots;
	secondSet_ = secondSet;
	return changes;
}

Request::Answer Request::Tick(const std::optional<Table>& slots, bool had, uint64_t now) {
	if (!Active()) return Answer::None;
	const int slot = slot_;
	if (slots && SkillFacts::Same((*slots)[static_cast<size_t>(slot)], skill_)) {
		Clear();
		return had ? Answer::Already : Answer::Made;
	}
	if (now - asked_ < AnswerMs) return Answer::None;
	Clear();
	return Answer::Refused;
}
}
