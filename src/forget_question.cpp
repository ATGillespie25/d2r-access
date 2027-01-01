#include "forget_question.h"

#include "menu_ask.h"

#include <windows.h>

#include <algorithm>

namespace D2RAccess::ForgetQuestion {
namespace {
// Windows gives a modifier's press under its own code and under that of its side.
int Modifier(int key) {
	switch (key) {
	case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return VK_SHIFT;
	case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return VK_CONTROL;
	case VK_MENU: case VK_LMENU: case VK_RMENU: return VK_MENU;
	default: return 0;
	}
}
// The screen reader's own keys: Ctrl stops speech, and the others are its modifiers. They ask for nothing in the game.
bool ScreenReaders(int key) { return Modifier(key) == VK_CONTROL || key == VK_INSERT || key == VK_CAPITAL || key == VK_NUMLOCK; }
}

// A key that is neither the one that asks nor the screen reader's.
bool Question::Another(const Pressed& pressed) const {
	if (pressed.pad) return true;
	const bool exact = pressed.shift == (with_.modifier == VK_SHIFT) && pressed.control == (with_.modifier == VK_CONTROL)
		&& pressed.alt == (with_.modifier == VK_MENU);
	return std::ranges::any_of(pressed.keys, [&](int key) {
		if (key == with_.key) return !exact && !fresh_ && !pressed.asks; // with another modifier it is another key
		return !ScreenReaders(key) && !(with_.modifier && Modifier(key) == with_.modifier);
	});
}

const char* Question::Look(const Standing& now, const Pressed& pressed, bool down) {
	if (!down) up_ = true;
	const char* why = nullptr;
	if (!stands_) {}
	else if (now.dead) why = "the character died";
	else if (now.level != at_.level || now.turns != at_.turns) why = "another area or game";
	else if (!now.plays) why = "the keys are no longer play's";
	else if (now.panels != at_.panels) why = "a window opened or closed";
	else if (Another(pressed)) why = "another key";
	fresh_ = false;
	if (why) stands_ = false;
	return why;
}

Question::Heard Question::Press(const Standing& now, Binding with, bool repeat, uint64_t ms) {
	// The loader repeats a key that is held. Its word that the key came up can be missing, and then the eye on the key counts.
	const bool held = repeat && !up_ && with.key == with_.key;
	up_ = false;
	if (held) return Heard::Nothing;
	fresh_ = true;
	if (stands_ && with.key == with_.key && with.modifier == with_.modifier) {
		if (ms - ms_ < MenuAsk::BounceMs) return Heard::Nothing;
		stands_ = false;
		return Heard::Forget;
	}
	stands_ = now.plays && !now.dead;
	with_ = with, at_ = now, ms_ = ms;
	return Heard::Ask;
}
}
