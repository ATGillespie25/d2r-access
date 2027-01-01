#include "box_typing.h"

#include <utility>

namespace D2RAccess::BoxTyping {
Step Session::Begin(uintptr_t box, uint64_t now) {
	if (!box) return {};
	if (state_ != State::Idle && box == box_) return {};
	*this = {};
	state_ = State::Asked;
	box_ = box;
	focus_.Begin(now);
	return {.focus = true};
}

Step Session::Next(const Look& look) {
	if (state_ == State::Idle) return {};
	// The cursor went on, whatever took it.
	if (look.box != box_) { End(); return {}; }
	if (state_ == State::Asked) {
		if (look.takesKeys) {
			state_ = State::Typing;
			changes_ = look.changes;
			return {.say = Say::Typing};
		}
		if (!focus_.Over(look.now)) return {.focus = true};
		End();
		return {.say = Say::Refused};
	}
	if (look.takesKeys) without_ = false;
	else {
		if (!std::exchange(without_, true)) focus_.Begin(look.now);
		if (!focus_.Over(look.now)) return {.focus = true};
		End();
		return {.say = Say::Stopped};
	}
	const bool changed = std::exchange(changes_, look.changes) != look.changes;
	// A change seen together with a letter is taken for that letter's.
	if (changed || !look.readable) owed_ = false;
	else if (look.typed || look.pasted) {
		owed_ = true;
		owedPaste_ = look.pasted != 0;
		answer_.Begin(look.now);
	} else if (owed_ && answer_.Over(look.now)) {
		owed_ = false;
		return {.say = owedPaste_ ? Say::NotPasted : Say::NotTaken};
	}
	return {};
}
}
