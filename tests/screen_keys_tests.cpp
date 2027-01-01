#include "screen_keys.h"
#include "test_support.h"

#include <iterator>

using namespace D2RAccess::ScreenKeys;

namespace {
// How many ms after a press it is answered that nothing came of it, with a panel opening `opens` updates later; 0 for never.
uint64_t Answered(uint64_t each, int opens = -1) {
	Watch watch;
	unsigned panels = 5;
	uint64_t now = 1000;
	(void)watch.Next({.menu = true, .panels = panels}, now);
	const uint64_t pressed = now += each;
	for (int update = 0; update < 200; ++update, now += each) {
		if (update == opens) ++panels;
		if (watch.Next({.menu = true, .pressed = update == 0, .panels = panels}, now)) return now - pressed;
	}
	return 0;
}

void AtEveryPace() {
	for (const uint64_t each : {7u, 16u, 143u}) { // 144, 60 and 7 updates a second
		Check(Answered(each) >= AnswerMs, "a key that opens nothing is answered");
		Check(Answered(each) < 500, "and soon");
		for (const int opens : {0, 1, 2}) Check(Answered(each, opens) == 0, "one that opens a screen has the screen for an answer");
	}
}

void Otherwise() {
	Watch watch;
	(void)watch.Next({.panels = 1}, 0);
	Check(!watch.Next({.pressed = true, .panels = 1}, 10) && !watch.Next({.menu = true, .panels = 1}, 1000), "in play the keys have their screens");
	(void)watch.Next({.menu = true, .pressed = true, .panels = 1}, 1010);
	(void)watch.Next({.panels = 1}, 1020);
	for (uint64_t now = 1030; now < 2000; now += 10) Check(!watch.Next({.menu = true, .panels = 1}, now), "the menu gone, the key is forgotten");
	(void)watch.Next({.menu = true, .pressed = true, .panels = 1}, 2000);
	(void)watch.Next({.menu = true, .panels = 1}, 2050);
	(void)watch.Next({.menu = true, .pressed = true, .panels = 1}, 2090);
	Check(!watch.Next({.menu = true, .panels = 1}, 2120), "a second press has its own time");
	(void)watch.Next({.menu = true, .panels = 1}, 2150);
	Check(watch.Next({.menu = true, .panels = 1}, 2200) && !watch.Next({.menu = true, .panels = 1}, 2300), "and both one answer");
}
}

int main() {
	AtEveryPace();
	Otherwise();
	Passed();
}
