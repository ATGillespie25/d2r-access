#pragma once

#include "patience.h"

#include <cstdint>

// When a box of text is typed in. Standing on it does not start that: Enter or A does, and only once the game says that
// letters go into it is the player told so. While they type the box is kept in the game's focus, which the loader's form
// moves to another box as it refreshes, and a key that changed nothing is answered. Pure: text_entry.h joins it to the
// game. docs/keyboard-play.md#typing-in-a-box
namespace D2RAccess::BoxTyping {
// Both are waits for the game's own answer, as nothing signals a focus or a letter that was refused. Each lasts for some
// updates as well, since the game answers in one and a slow one is longer than half the time.
inline constexpr int Updates = 3;
// How long a box has to take the game's focus, and to take it back, before the player hears that it did not.
inline constexpr uint64_t FocusMs = 250;
// A letter or a paste that has changed nothing by then was not taken.
inline constexpr uint64_t AnswerMs = 400;

enum class Say : uint8_t {
	Nothing,
	Typing,    // letters go into the box from now on
	Refused,   // the box did not take the focus
	Stopped,   // the box lost it and did not get it back
	NotTaken,  // a letter changed nothing: the box is full, or does not hold that letter
	NotPasted, // nor did a paste
};
// `focus`: the box is to be given the game's focus.
struct Step { Say say = Say::Nothing; bool focus = false; };
// What an update finds.
struct Look {
	uintptr_t box = 0;      // the one the cursor is on, 0 for none
	bool takesKeys = false; // as the game says of the box typed in
	bool readable = true;   // whether a change of its text can be seen
	uint32_t changes = 0;   // counted up with each change of the text
	uint32_t typed = 0;     // letters the game was given since the last look
	uint32_t pasted = 0;    // and pastes
	uint64_t now = 0;
};

class Session {
public:
	Step Begin(uintptr_t box, uint64_t now);
	Step Next(const Look& look);
	void End() { *this = {}; }
	// Letters go into the box.
	bool Typing() const { return state_ == State::Typing; }
	// A letter or a paste is unanswered. The wait for the focus is shorter than a settle's quiet.
	bool Waits() const { return owed_; }
	// The box being typed in, or asked for.
	uintptr_t Box() const { return box_; }

private:
	enum class State : uint8_t { Idle, Asked, Typing };
	State state_ = State::Idle;
	uintptr_t box_ = 0;
	bool without_ = false; // Typing: the box is without the focus
	Patience focus_{Updates, FocusMs};
	uint32_t changes_ = 0;
	bool owed_ = false, owedPaste_ = false; // a key is unanswered
	Patience answer_{Updates, AnswerMs};
};
}
