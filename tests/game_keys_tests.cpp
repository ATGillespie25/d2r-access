#include "game_keys.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::GameKeys;

namespace {
Look At(int key, std::array<bool, Columns> filled) {
	Look look{.plays = true, .filled = filled};
	if (key) look.down[static_cast<size_t>(key - 1)] = true;
	return look;
}

// 2026-12-30: the keys were silent on an empty belt, at 12 percent life too.
void APotionKey() {
	Belt belt;
	(void)belt.Next(At(0, {true}));
	Check(belt.Next(At(2, {true})) == Answer::Empty, "an empty slot is said to be empty");
	Check(belt.Next(At(2, {true})) == Answer::None, "once a press");
	(void)belt.Next(At(0, {true}));
	Check(belt.Next(At(1, {true})) == Answer::None, "a potion drunk is the game's to sound");
	(void)belt.Next(At(0, {true}));
	Check(belt.Next(At(1, {})) == Answer::None, "also when it is gone from the belt by the time the key is seen");
	(void)belt.Next(At(0, {}));
	Check(belt.Next(At(1, {})) == Answer::Empty, "the press after the last one finds none");
}

void Elsewhere() {
	Belt belt;
	(void)belt.Next({.plays = true});
	Check(belt.Next({.plays = true, .down = {true}}) == Answer::Unread, "a belt that can't be read is not called empty");
	belt = {};
	Check(belt.Next({.down = {true}}) == Answer::None, "in a menu the key is the game's");
	Check(belt.Next(At(1, {})) == Answer::None, "and one held since is no press of play");
	belt = {};
	Check(belt.Next({.dead = true, .down = {false, true}}) == Answer::Dead, "the dead drink nothing");
}
}

int main() {
	APotionKey();
	Elsewhere();
	Passed();
}
