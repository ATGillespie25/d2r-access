#pragma once

#include <D2RLPlugin/api.h>

#include <string>

// A text typed by a test, letter after letter, as keys of the game's own window: each goes down there as a message, the
// game makes a character of it as of any key, and that character is made the one that was asked for, whatever Shift or
// Caps Lock say on the real keyboard. Nothing of the text is ever logged: it may be a password. UI thread, test mode
// alone. docs/background/driving.md#typed-text
namespace D2RAccess::TestTyping {
enum class State {
	Typing,
	Done,
	NoWindow,
	NoKey,     // the keyboard's layout has no key for a letter
	Swallowed, // a key was pressed and the game made no character of it
};
// False outside test mode, and while a text is being typed.
bool Begin(const std::string& text);
// Each update until it isn't Typing any more. A key goes down in one and comes up as the next one ends, as a tap does.
State Next();
void AfterUpdate();
// How many letters the game has made characters of.
size_t Typed();
// Lets go of the key and forgets the rest.
void Stop();
}
