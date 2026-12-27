#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

// Which skill came to which of the eight slots while the list of skills was open, and whether an
// assignment asked for was made. Pure; docs/skill-hotkeys.md#assigning.
namespace D2RAccess::SkillAssign {
inline constexpr int Slots = 8, NoSkill = -1;
inline constexpr uint64_t AnswerMs = 500; // Policy: a slot that has not changed by then was refused
// MEASURED 2026-12-27: the skill's own words follow the slot's change by 33 to 50 ms.
inline constexpr uint64_t FollowMs = 500;
// Whether the skill's own words, changed at `now`, only repeat the change said at `said` (0: none was).
constexpr bool Told(uint64_t said, uint64_t now) { return said && now - said <= FollowMs; }
using Table = std::array<int, Slots>;

struct Change { int slot = 0, skill = NoSkill, before = NoSkill; };

class Watch {
public:
	// The slots as they are now, the same on every update while the list is open; nothing when they
	// cannot be read. The first look, and one at the other weapon set, only learns them. Those that
	// got a skill come first, those that lost theirs after.
	std::vector<Change> Look(const std::optional<Table>& slots, bool secondSet);
	void Clear() { known_.reset(); }
private:
	std::optional<Table> known_;
	bool secondSet_ = false;
};

class Request {
public:
	enum class Answer : uint8_t { None, Made, Already, Refused };
	void Ask(int slot, int skill, uint64_t now) { slot_ = slot; skill_ = skill; asked_ = now; }
	// `had`: the slot held that skill when it was asked for.
	Answer Tick(const std::optional<Table>& slots, bool had, uint64_t now);
	void Clear() { slot_ = -1; }
	bool Active() const { return slot_ >= 0; }
	int Slot() const { return slot_; }
	int Skill() const { return skill_; }
private:
	int slot_ = -1, skill_ = NoSkill;
	uint64_t asked_ = 0;
};
}
