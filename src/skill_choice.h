#pragma once

#include <cstdint>

// What came of a click on a skill of the list of skills: the list shuts without a word, and only the hand tells.
// Pure. docs/skill-hotkeys.md#choosing-with-a
namespace D2RAccess::SkillChoice {
inline constexpr uint64_t AnswerMs = 1500; // Policy: a hand without the skill by then was refused it; a slow server gets this long

enum class Answer : uint8_t { None, Held, Refused };

class Request {
public:
	void Ask(int skill, uint64_t now) { skill_ = skill; asked_ = now; }
	// `holds`: the hand has the skill now. `listOpen`: the game has not yet shut the list, as it does on a choice,
	// so a skill the hand had all along is not taken for the answer. `clicking`: the button is not let go yet.
	Answer Tick(bool holds, bool listOpen, bool clicking, uint64_t now) {
		if (!Active()) return Answer::None;
		if (clicking) asked_ = now;
		const bool late = now - asked_ >= AnswerMs;
		if (holds ? listOpen && !late : !late) return Answer::None;
		Clear();
		return holds ? Answer::Held : Answer::Refused;
	}
	void Clear() { skill_ = -1; }
	bool Active() const { return skill_ >= 0; }
	int Skill() const { return skill_; }
private:
	int skill_ = -1; // Attack is skill 0
	uint64_t asked_ = 0;
};
}
