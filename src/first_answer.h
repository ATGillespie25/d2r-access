#pragma once

#include <utility>

namespace D2RAccess {
// Which words of a key held down answer its press, and so cut in on what is being said: the first, unless the game
// was given something to do before them and is heard. What comes after is news of the hold, and waits its turn.
class FirstAnswer {
public:
	void Pressed() { owed_ = true; }
	void Acted() { owed_ = false; }
	// Words are about to be said: whether they are the answer.
	bool Take() { return std::exchange(owed_, false); }
private:
	bool owed_ = false;
};
}
