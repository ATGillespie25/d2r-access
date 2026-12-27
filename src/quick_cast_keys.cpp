#include "quick_cast_keys.h"

#include "skill_facts.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::QuickCastKeys {
namespace {
// Summons that stand where they are cast, by skills.txt id. A quick cast with nothing under the pointer goes to the
// ground beneath it, and the pointer is parked in a corner. INFERRED from their names (generated/skill_tree.h).
constexpr int Placed[] = {
	28, 32,                                           // Decoy, Valkyrie
	75, 85, 94,                                       // Clay, Blood and Fire Golem
	221, 222, 226, 227, 231, 236, 237, 241, 246, 247, // the Druid's
	268, 279,                                         // Shadow Warrior, Shadow Master
	373, 376, 377, 382,                               // the Warlock's demons
};
constexpr uint32_t Walk = 0x01, WalkToUnit = 0x02, Run = 0x03, RunToUnit = 0x04, Stick = 0x42; // docs/keyboard-actions.md
}

Route Choose(int skill, const Play::HeldPress& key) {
	using SkillFacts::Needs;
	if (skill == NoSkill) return {.why = "the slot shows no skill"};
	if (SkillFacts::IsAura(skill)) return {.why = "an aura stays on"};
	if (Generated::SkillTargetsCorpse(skill)) return {.why = "a corpse skill"};
	if (key.Pointed()) return {.why = "an arrow or S is held"};
	if (key.inPlace) return {.why = "Shift is held"};
	if (SkillFacts::MovesPlayer(skill) || SkillFacts::IsPortal(skill) || std::ranges::binary_search(Placed, skill)) return {.why = "it goes to bare ground"};
	const Needs needs = SkillFacts::NeedsOf(skill);
	if (needs != Needs::Nothing && needs != Needs::Enemy) return {.why = "it has a target of its own"};
	return {.quick = true, .enemy = SkillFacts::Fights(skill)};
}

bool Keys::Down() const { return std::ranges::any_of(keys_, &Key::down); }

bool Keys::LetGo() {
	bool any = false;
	for (Key& key : keys_) any = (!std::exchange(key.over, true) && key.down) || any;
	return any;
}

void Keys::Press(int slot, int skill, const Now& now) {
	if (!Busy()) {
		before_ = now.hands;
		changed_ = false;
	}
	settling_ = false;
	keys_[static_cast<size_t>(slot)] = {.down = true, .skill = skill, .since = now.ms};
	watch_ = {.on = true, .slot = slot, .skill = skill, .since = now.ms, .casts = now.casts};
	watch_.stale = now.acting;
	last_ = now.ms;
}

void Keys::Up(int slot, const Now& now) {
	keys_[static_cast<size_t>(slot)].down = false;
	if (Down()) return;
	settling_ = true;
	released_ = now.ms;
}

void Keys::Release(int slot, uint64_t now, std::vector<Told>& told) {
	Key& key = keys_[static_cast<size_t>(slot)];
	key.down = false;
	told.push_back({Event::Release, slot, key.skill, now - key.since});
	if (Down()) return;
	settling_ = true;
	released_ = now;
}

std::vector<Told> Keys::Tick(const Now& now, const std::array<bool, Play::SkillSlots>& held) {
	std::vector<Told> told;
	const uint64_t passed = now.ms - std::exchange(last_, now.ms);
	if (Busy() && now.hands != before_) changed_ = true;
	if (!now.still) moved_ = now.ms;
	if (watch_.on) {
		if (!now.acting) watch_.stale = false;
		// Any one sign is enough. The game's quick cast casts once for a key, however long it is held, so a cast seen is
		// the last word on it.
		if (now.casts != watch_.casts || now.paid || (!watch_.stale && now.acting)) {
			if (!std::exchange(watch_.began, true)) told.push_back({Event::Began, watch_.slot, watch_.skill, now.ms - watch_.since});
		} else if (now.still) watch_.dry += passed;
		if (!now.ours || (watch_.began && !Down(watch_.slot))) watch_.on = false;
		else if (!watch_.began && ((now.gone && now.ms - watch_.since >= LeastHoldMs) || watch_.dry >= DryMs || now.ms - watch_.since >= WatchMs)) {
			watch_.on = false;
			if (Down(watch_.slot)) Release(watch_.slot, now.ms, told);
			told.push_back({now.gone ? Event::Missed : Event::Refused, watch_.slot, watch_.skill, now.ms - watch_.since});
		}
	}
	for (int slot = 0; slot < Play::SkillSlots; ++slot) {
		const Key& key = keys_[static_cast<size_t>(slot)];
		if (key.down && (key.over || !held[static_cast<size_t>(slot)]) && now.ms - key.since >= LeastHoldMs) Release(slot, now.ms, told);
	}
	if (!settling_) return told;
	const uint64_t since = now.ms - released_;
	// Hands that were seen to change are back as soon as they are as before. An answer may still be on its way when
	// they were not. The game keeps its skill in the hand for as long as it walks up to cast it.
	const bool late = now.ms - (std::max)(released_, moved_) >= SettleMs || since >= WatchMs;
	if (now.hands == before_ ? changed_ : late) told.push_back({now.hands == before_ ? Event::Back : Event::Kept, -1, NoSkill, since});
	else if (now.hands == before_ && since >= SettleMs) told.push_back({Event::Unchanged, -1, NoSkill, since});
	else return told;
	settling_ = false;
	return told;
}

bool CommandTrace::Due(uint32_t op, int32_t a, int32_t b, uint64_t now) {
	if (op == Walk || op == Run || op == Stick) return false;
	// A walk to a unit is given again as the unit moves, with the same arguments.
	const bool same = op == op_ && a == a_ && b == b_ && now - at_ < (op == WalkToUnit || op == RunToUnit ? 4 : 1) * RepeatMs;
	if (same) return false;
	op_ = op;
	a_ = a;
	b_ = b;
	at_ = now;
	return true;
}
}
