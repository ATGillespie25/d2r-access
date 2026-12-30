#include "box_typing.h"

#include <utility>

namespace D2RAccess::BoxTyping {
Step Session::Begin(uintptr_t box, uint64_t now) {
	if (!box) return {};
	if (state_ != State::Idle && box == box_) return {};
	*this = {};
	state_ = State::Asked;
	box_ = box;
	since_ = now;
	return {.focus = true};
}

Step Session::Next(const Look& look) {
	if (state_ == State::Idle) return {};
	// The cursor went on, whatever took it.
	if (look.box != box_) { End(); return {}; }
	if (state_ == State::Asked) {
		if (look.takesKeys) {
			state_ = State::Typing;
			since_ = 0;
			changes_ = look.changes;
			return {.say = Say::Typing};
		}
		if (look.now - since_ < FocusMs) return {.focus = true};
		End();
		return {.say = Say::Refused};
	}
	if (look.takesKeys) since_ = 0;
	else {
		if (!since_) since_ = look.now;
		if (look.now - since_ < FocusMs) return {.focus = true};
		End();
		return {.say = Say::Stopped};
	}
	const bool changed = std::exchange(changes_, look.changes) != look.changes;
	// A change seen together with a letter is taken for that letter's.
	if (changed || !look.readable) owedAt_ = 0;
	else if (look.typed || look.pasted) { owedAt_ = look.now; owedPaste_ = look.pasted != 0; }
	else if (owedAt_ && look.now - owedAt_ >= AnswerMs) {
		owedAt_ = 0;
		return {.say = owedPaste_ ? Say::NotPasted : Say::NotTaken};
	}
	return {};
}
}
