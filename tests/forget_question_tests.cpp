#include "forget_question.h"
#include "test_support.h"

#include <windows.h>

#include <vector>

// The question before a level's exploration is forgotten: what answers it, and everything that ends it.
using namespace D2RAccess::ForgetQuestion;
using Heard = Question::Heard;

namespace {
constexpr Binding ShiftO{'O', VK_SHIFT};
constexpr uint64_t Start = 100'000, Later = 1'000;
const std::vector<std::string> Hud{"HudPanel"};

Standing Playing() { return {.plays = true, .level = 2, .turns = 5, .panels = Hud}; }

struct Game {
	Question question;
	Standing standing = Playing();
	uint64_t now = Start;
	// One update in which these keys went down.
	const char* Update(std::vector<int> keys = {}, int modifier = 0, bool down = false, bool pad = false) {
		now += 16;
		return question.Look(standing, {.keys = keys, .pad = pad, .shift = modifier == VK_SHIFT, .control = modifier == VK_CONTROL, .alt = modifier == VK_MENU}, down);
	}
	// The key as the loader and the poll have it: the press, an update that sees it, and its coming up.
	Heard Press(Binding with = ShiftO) {
		now += 16;
		const std::vector<int> keys{with.modifier, with.key};
		(void)question.Look(standing, {.keys = keys, .shift = with.modifier == VK_SHIFT, .control = with.modifier == VK_CONTROL,
			.alt = with.modifier == VK_MENU, .asks = true}, true);
		const auto heard = question.Press(standing, with, false, now);
		(void)Update({}, with.modifier, true);
		(void)Update();
		return heard;
	}
};
Game Asked() {
	Game game;
	Check(game.Press() == Heard::Ask && game.question.Stands(), "the first press asks");
	game.now += Later;
	return game;
}

void Answers() {
	Game game = Asked();
	Check(game.Press() == Heard::Forget && !game.question.Stands(), "the second forgets");
	game.now += Later;
	Check(game.Press() == Heard::Ask, "and the third asks again");
	// Ten minutes of updates in which nothing happens, then ten more in one.
	game = Asked();
	for (int update = 0; update < 10 * 60 * 60; ++update) if (game.Update()) Check(false, "time alone ends nothing");
	game.now += 10 * 60 * 1000;
	Check(game.Press() == Heard::Forget, "a second press long afterwards forgets, with nothing between");
}

// One way the question ends: the next press asks.
template <typename Change> void Ends(const char* what, Change change) {
	Game game = Asked();
	Check(change(game) != nullptr && !game.question.Stands(), what);
	game.standing = Playing();
	game.now += Later;
	Check(game.Press() == Heard::Ask, "and the next press asks anew");
}

void WhatEndsIt() {
	Ends("a key of the mod", [](Game& game) { return game.Update({VK_OEM_PERIOD}); });
	Ends("a key of the game", [](Game& game) { return game.Update({'1'}); });
	Ends("an arrow", [](Game& game) { return game.Update({VK_UP}); });
	Ends("a button of the mouse", [](Game& game) { return game.Update({VK_LBUTTON}); });
	Ends("a press on a pad", [](Game& game) { return game.Update({}, 0, false, true); });
	Ends("Alt, which shows the items on the ground", [](Game& game) { return game.Update({VK_MENU, VK_LMENU}, VK_MENU); });
	Ends("the same key with no modifier", [](Game& game) { return game.Update({'O'}); });
	Ends("or with another, which is another key", [](Game& game) { return game.Update({VK_CONTROL, 'O'}, VK_CONTROL); });
	Ends("another area", [](Game& game) { game.standing.level = 3; return game.Update(); });
	Ends("another game, or the character revived", [](Game& game) { ++game.standing.turns; return game.Update(); });
	Ends("death", [](Game& game) { game.standing.dead = true; return game.Update(); });
	Ends("a menu, a dialog, a loading screen or another program in front", [](Game& game) { game.standing.plays = false; return game.Update(); });
	Ends("a window opened that leaves the keys to play", [](Game& game) { game.standing.panels.push_back("MessageLog"); return game.Update(); });
	Ends("or closed", [](Game& game) { game.standing.panels.clear(); return game.Update(); });
	// In the very update of the second press.
	Game game = Asked();
	const std::vector<int> both{'1', 'O'};
	Check(game.question.Look(game.standing, {.keys = both, .shift = true, .asks = true}, true) != nullptr
		&& game.question.Press(game.standing, ShiftO, false, game.now) == Heard::Ask, "another key in the update of the second press: it asks");
	game = Asked();
	game.standing.level = 3;
	Check(game.Press() == Heard::Ask && game.Update() == nullptr && game.question.Stands(), "a press that finds another area asks about that one");
}

void WhatDoesNot() {
	Game game = Asked();
	Check(!game.Update({VK_CONTROL, VK_LCONTROL}, VK_CONTROL), "Ctrl, which only hushes the screen reader");
	Check(!game.Update({VK_INSERT}) && !game.Update({VK_CAPITAL}) && !game.Update({VK_NUMLOCK}), "nor its modifiers");
	Check(!game.Update({VK_SHIFT, VK_LSHIFT}, VK_SHIFT), "nor Shift, on the way to the second press");
	Check(game.Press() == Heard::Forget, "the question stood through them");
	// The key's own press, seen by the poll only after the loader told of it, when Shift may be up again.
	game = {};
	Check(game.question.Press(game.standing, ShiftO, false, game.now) == Heard::Ask && !game.Update({VK_SHIFT, 'O'}), "the press that asks does not end its own question");
	Check(game.Update({'O'}) != nullptr, "but the letter alone does afterwards");
}

void Held() {
	Game game;
	Check(game.question.Press(game.standing, ShiftO, false, game.now) == Heard::Ask, "a press");
	for (int repeat = 0; repeat < 100; ++repeat) {
		Check(!game.Update({}, VK_SHIFT, true) && game.question.Press(game.standing, ShiftO, true, game.now) == Heard::Nothing, "what a held key repeats is no answer");
	}
	Check(game.question.Stands() && !game.Update() && game.Press() == Heard::Forget, "let go and pressed again, it is");
	// The loader never told of the key's coming up, but it was seen up.
	game = Asked();
	Check(game.question.Press(game.standing, ShiftO, true, game.now) == Heard::Forget, "a key seen up is a press of its own whatever the loader says");
	game = {};
	Check(game.question.Press(game.standing, ShiftO, false, game.now) == Heard::Ask && !game.Update()
		&& game.question.Press(game.standing, ShiftO, false, game.now + 30) == Heard::Nothing && game.question.Stands(), "a switch that bounces answers nothing");
	// The other binding of the key.
	game = Asked();
	Check(game.Press({VK_F9, 0}) == Heard::Ask && game.question.Stands(), "another key bound to it is another key: it asks");
}
}

int main() {
	Answers();
	WhatEndsIt();
	WhatDoesNot();
	Held();
	Passed();
}
