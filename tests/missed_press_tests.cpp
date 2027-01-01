#include "missed_press.h"
#include "test_support.h"

#include <vector>

using namespace D2RAccess;
using namespace MissedPress;

namespace {
constexpr uint64_t Step = 16;

struct Watched {
	Key key;
	Look look{.ms = 1000, .plays = true};
	std::vector<Found> found;
	void Run(uint64_t length) {
		for (const uint64_t end = look.ms + length; look.ms < end; look.ms += Step) {
			if (const Found now = key.Next(look); now != Found::None) found.push_back(now);
			look.broke = look.reported = false;
		}
	}
	void Tap(bool reported, uint64_t length = 80) {
		look.down = true;
		look.reported = reported;
		Run(length);
		look.down = false;
		Run(100);
	}
	// F takes the stairs, and is still down as the level changes: the loading is no play.
	void Stairs(bool holdOn) {
		look.down = look.reported = true;
		Run(32);
		look.plays = false;
		look.broke = true;
		Run(200);
		if (!holdOn) look.down = false;
		look.plays = true;
		Run(200);
		look.down = false;
		Run(300);
	}
};

void AfterTheStairs() {
	for (const bool holdOn : {false, true}) {
		Watched game;
		game.Run(100);
		game.Stairs(holdOn);
		Check(game.found.empty(), "the press that took the stairs is not told of again");
		const uint64_t pressed = game.look.ms;
		game.look.down = true;
		while (game.found.empty() && game.look.ms < pressed + 1000) game.Run(Step);
		Check(game.found == std::vector{Found::Missed} && game.look.ms - pressed <= GraceMs + 2 * Step, "the next one, which the loader keeps to itself, is found at once");
		game.Run(2000);
		Check(game.found.size() == 1, "once, however long it is held");
		game.look.down = false;
		game.Run(100);
		game.Tap(true);
		Check(game.found.size() == 1, "and the one after it, which is reported, is not");
	}
	Watched level;
	level.look.down = level.look.reported = true;
	level.Run(32);
	level.look.broke = true;
	level.Run(32);
	level.look.down = false;
	level.Run(32);
	level.Tap(false, 20);
	Check(level.found == std::vector{Found::Missed}, "a change of level that takes no time does it too, and a press shorter than the wait counts");
}

// SEEN at the Cave's stairs: down 50 ms, up 35 ms before "Loading", which shows 20 before the level has changed.
void LetGoBeforeTheChange() {
	for (const uint64_t before : {uint64_t{0}, uint64_t{35}, uint64_t{70}}) {
		Watched game;
		game.Run(100);
		game.look.down = game.look.reported = true;
		game.Run(50);
		game.look.down = false;
		game.Run(before + Step);
		game.look.broke = true;
		game.Run(200);
		Check(game.found.empty(), "nothing was pressed since");
		game.Tap(false);
		Check(game.found == std::vector{Found::Missed}, "a key let go just before the change had its release missed as well, and its next press counts");
	}
	Watched slow;
	slow.look.down = slow.look.reported = true;
	slow.Run(50);
	slow.look.down = false;
	slow.Run(Step);
	slow.look.ms += 400;
	slow.look.broke = true;
	slow.Run(100);
	slow.Tap(false);
	Check(slow.found == std::vector{Found::Missed}, "also when the update that loads the level takes long");
	Watched before;
	before.Tap(true);
	before.Run(LetGoMs + 2 * Step);
	before.look.broke = true;
	before.Run(100);
	before.Tap(false);
	Check(before.found == std::vector{Found::Unreported}, "one let go well before it explains nothing");
}

// Before a game starts the loader reports no key at all: Ctrl+S on the main menu.
void Deaf() {
	Watched menu;
	menu.look.deaf = true;
	menu.Run(100);
	for (size_t press = 1; press <= 2; ++press) {
		menu.Tap(false);
		Check(menu.found.size() == press && menu.found.back() == Found::Missed, "every press is found, each once");
	}
	menu.Tap(true);
	Check(menu.found.size() == 2, "and one reported all the same is the loader's");
}

void Reported() {
	Watched game;
	game.Stairs(false);
	game.Tap(true);
	Check(game.found.empty(), "a press reported is the loader's to carry out");
	game.look.reported = true;
	game.Run(Step);
	game.Tap(false);
	Check(game.found.empty(), "also when the report came just before the key was seen down");
	Watched late;
	late.Stairs(false);
	late.look.down = true;
	late.Run(2 * Step);
	late.look.reported = true;
	late.Run(500);
	Check(late.found.empty(), "or a little after");
}

void NoPressOfPlay() {
	Watched typed;
	typed.Run(100);
	typed.Tap(false);
	Check(typed.found == std::vector{Found::Unreported}, "with nothing to explain it, it is only logged: a letter typed must not walk");
	Watched menu;
	menu.look.plays = false;
	menu.Tap(true);
	Check(menu.found == std::vector{Found::Unplayed}, "out of play it is told apart");
	menu.look.down = true;
	menu.look.plays = true;
	menu.Run(500);
	Check(menu.found.size() == 1, "and one that went down as play began is none of play");
}


// A skill key the loader swallowed means what it meant as it went down, whatever the describe key does by the time it is made up.
void WithTheDescribeKeyDown() {
	for (const bool down : {true, false}) {
		Watched game;
		game.look.deaf = true;
		game.Run(100);
		game.look.down = true;
		game.look.describing = down;
		game.Run(Step);
		game.look.describing = !down;
		game.Run(200);
		Check(game.found == std::vector{Found::Missed} && game.key.Describing() == down, "the describe key as it was at the press");
	}
}
}

int main() {
	WithTheDescribeKeyDown();
	AfterTheStairs();
	LetGoBeforeTheChange();
	Deaf();
	Reported();
	NoPressOfPlay();
	Passed();
}
