#pragma once

#include "hold_stack.h"
#include "play_command.h"

#include <bitset>
#include <cstddef>
#include <optional>

// Which held skill key goes on when the one pressed after it is done. Pure, unit-tested with cast_gate.h
// (tests/skill_turns_tests.cpp).
namespace D2RAccess::SkillTurns {
class Turns {
public:
	// Every update: a key that came up may begin again.
	void Look(int slot, bool held) { if (!held) spent_.reset(At(slot)); }
	void Pressed(int slot) { spent_.reset(At(slot)); }
	// It has done its work, and held on it does nothing more.
	void Done(int slot) { spent_.set(At(slot)); }
	// A menu, a death, another level or the stop key: no key held through it goes on.
	void Drop() { spent_.set(); }
	// `last`: the hold pressed last of all those still down, a key that walks included.
	std::optional<Play::HeldPress> Next(const std::optional<Play::HeldPress>& last) const {
		const int slot = last ? Play::SkillSlot(last->command) : -1;
		return slot >= 0 && !spent_[At(slot)] ? last : std::nullopt;
	}
private:
	static constexpr size_t At(int slot) { return static_cast<size_t>(slot); }
	std::bitset<Play::SkillSlots> spent_;
};
}
