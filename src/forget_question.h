#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// The question before a level's exploration is forgotten, which can't be taken back: the first press asks, the second
// forgets. It stands for as long as nothing else has happened, however long that is, and ends on anything that has, so that
// a late press never does what the player no longer has in mind. Where it can't be told, it ends. Pure. docs/exploration.md
namespace D2RAccess::ForgetQuestion {
// The key that asks, as virtual keys: `modifier` is VK_SHIFT, VK_CONTROL or VK_MENU, or 0 for none.
struct Binding { int key = 0, modifier = 0; };

// How the player stands in the game. The question holds only while every part of it is as it was.
struct Standing {
	bool plays = false; // no menu, dialog or pause, the game in front, and no loading screen
	bool dead = false;
	int level = 0, turns = 0; // Play::Lifecycle's, its session's changes among the turns
	std::vector<std::string> panels; // every window open, those that leave the keys to play too
};

// What was pressed since the last update.
struct Pressed {
	std::span<const int> keys; // that went down, the mouse's buttons too
	bool pad = false;
	bool shift = false, control = false, alt = false; // held now
	bool asks = false; // the loader told of a press of the key that asks: what was held with it may be up again
};

class Question {
public:
	enum class Heard : uint8_t {
		Nothing, // the key is only held, or its switch bounced
		Ask,     // no question stood: it is to be asked, and stands from now on
		Forget,
	};
	// Once an update, before Press. `down`: whether the key of the last press is down. Why the question has just ended, for
	// the log; null when it has not, or none stood.
	const char* Look(const Standing& now, const Pressed& pressed, bool down);
	// The key was pressed. `repeat`: the loader has not told of its coming up since the press before.
	Heard Press(const Standing& now, Binding with, bool repeat, uint64_t ms);
	bool Stands() const { return stands_; }
	Binding With() const { return with_; }
	void Drop() { *this = {}; }
private:
	bool Another(const Pressed& pressed) const;
	bool stands_ = false;
	bool up_ = true;    // the key has been seen up since its last press
	bool fresh_ = false; // it was pressed in the update before, whose keys may be seen only now
	Binding with_;
	Standing at_;
	uint64_t ms_ = 0;
};
}
