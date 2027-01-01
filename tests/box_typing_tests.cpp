#include "box_typing.h"
#include "test_support.h"

using namespace D2RAccess::BoxTyping;

namespace {
constexpr uintptr_t Box = 7, Other = 8;
// A session looked at once an update.
struct Game {
	uint64_t each = 16, now = 1000;
	Session session;
	Step Next(Look look) { look.now = now += each; return session.Next(look); }
	// How long until it says something, as long as every update is like `look`; 0 when it never does, and `first` is what.
	uint64_t Until(const Look& look, Say& first) {
		const uint64_t from = now;
		while (now - from < 3000) if (const auto step = Next(look); step.say != Say::Nothing) { first = step.say; return now - from; }
		return 0;
	}
	// Letters already go into Box.
	void Start() {
		(void)session.Begin(Box, now);
		Check(Next({.box = Box, .takesKeys = true}).say == Say::Typing, "typing is said once the game takes keys");
	}
};
constexpr Look On{.box = Box, .takesKeys = true}, Without{.box = Box};

void TheFocus(uint64_t each) {
	Game game{each};
	auto& session = game.session;
	Say said{};
	Check(!session.Typing() && game.Next(On).say == Say::Nothing, "standing on a box starts nothing");
	Check(session.Begin(Box, game.now).focus && !session.Typing(), "Enter asks the game for its focus, and nothing is said yet");
	for (int update = 1; update < Updates; ++update) {
		const auto wait = game.Next(Without);
		Check(wait.focus && wait.say == Say::Nothing && !session.Typing(), "a box that has not taken it is asked again, in silence");
	}
	const uint64_t more = game.Until(Without, said);
	Check(said == Say::Refused && more + static_cast<uint64_t>(Updates - 1) * each >= FocusMs && !session.Box(), "one that never takes it is said to refuse, and never \"Typing\"");
	Check(session.Begin(Box, game.now).focus, "and Enter tries again");
	Check(game.Next(Without).focus && game.Next(Without).focus && game.Next(On).say == Say::Typing, "the game may take two updates for it");

	Check(game.Next(On).say == Say::Nothing, "said once");
	Check(!session.Begin(Box, game.now).focus && session.Typing(), "begun twice, it goes on");
	for (int times = 0; times < 2; ++times) {
		const auto lost = game.Next(Without), still = game.Next(Without);
		Check(lost.focus && lost.say == Say::Nothing && still.focus && session.Typing(), "focus the form moved away is taken back in silence");
		Check(game.Next(On).say == Say::Nothing, "and with it back nothing is said");
	}
	Check(game.Until(Without, said) >= FocusMs && said == Say::Stopped && !session.Typing(), "lost for good, the player hears that it stopped");
	game.Start();
	Check(game.Next({.box = Other, .takesKeys = true}).say == Say::Nothing && !session.Typing(), "the cursor going on ends it");
}

void AKey(uint64_t each) {
	Game game{each};
	auto& session = game.session;
	Say said{};
	game.Start();
	Look look = On;
	const auto key = [&](uint32_t typed, uint32_t pasted) { auto pressed = look; pressed.typed = typed; pressed.pasted = pasted; return game.Next(pressed).say; };
	Check(key(1, 0) == Say::Nothing && game.Next(look).say == Say::Nothing && session.Waits(), "a letter is given time");
	look.changes = 1;
	Check(game.Next(look).say == Say::Nothing && !session.Waits(), "its change answers it");
	Check(!game.Until(look, said), "and nothing more is owed");
	(void)key(1, 0);
	Check(game.Until(look, said) >= AnswerMs && said == Say::NotTaken && !session.Waits(), "a letter that changes nothing was not accepted");
	Check(!game.Until(look, said), "which is said once");
	(void)key(0, 1);
	Check(game.Until(look, said) >= AnswerMs && said == Say::NotPasted, "nor did a paste of nothing pass in silence");
	look.readable = false;
	(void)key(1, 0);
	Check(!game.Until(look, said), "of a box whose text cannot be read nothing is claimed");
}
}

int main() {
	for (const uint64_t each : {7u, 16u, 143u}) { // 144, 60 and 7 updates a second
		TheFocus(each);
		AKey(each);
	}
	Passed();
}
