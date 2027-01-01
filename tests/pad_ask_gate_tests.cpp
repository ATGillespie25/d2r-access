// The controller's A on a skill that can take a point: what of a press reaches the game (pad_ask_gate.h), and the one
// question it shares with the keyboard (menu_layer.h). skill_pad_ask.cpp joins the two over the game's focus.
#include "menu_layer.h"
#include "pad_ask_gate.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess;
using PadAskGate::Mode;

int main() {
	constexpr uint16_t A = 0x1000, B = 0x2000, Lb = 0x0100;
	{
		PadAskGate::Pad pad;
		PadAskGate::Seen seen;
		Check(pad.Feed(A, A, false, Mode::Off, seen) == A && !seen.kept && !seen.passed, "with nothing to ask, A is the game's");
		(void)pad.Feed(0, A, false, Mode::Off, seen);
		Check(pad.Feed(A, A, false, Mode::Keep, seen) == 0 && seen.kept, "the first press is kept");
		for (const Mode later : {Mode::Keep, Mode::Pass, Mode::Off}) {
			PadAskGate::Seen held;
			Check(pad.Feed(A, A, false, later, held) == 0 && !held.kept && !held.passed, "a held A spends nothing, whatever is decided meanwhile");
		}
		(void)pad.Feed(0, A, false, Mode::Pass, seen);
		PadAskGate::Seen second;
		Check(pad.Feed(A, A, false, Mode::Pass, second) == A && second.passed && !second.kept, "the second press reaches the game");
		Check(pad.Feed(A, A, false, Mode::Keep, second) == A, "and is the game's to its release");
		pad.Cut();
		Check(pad.Feed(A, A, false, Mode::Pass, second) == 0, "until the game has sent the point");
		Check(PadAskGate::After(Mode::Pass, second) == Mode::Keep, "a press gone through has to be asked about again");
	}
	{
		PadAskGate::Pad pad;
		PadAskGate::Seen seen;
		Check(pad.Feed(A | B, A, true, Mode::Pass, seen) == B && seen.kept, "with another button in use, A does not answer");
		(void)pad.Feed(0, A, false, Mode::Pass, seen);
		// A button, a stick, a trigger and a tab's shoulder button, each as the filter reports them.
		for (const auto& [buttons, other] : {std::pair<uint16_t, bool>{B, true}, {uint16_t{0}, true}, {Lb, true}}) {
			PadAskGate::Seen now;
			Check(pad.Feed(buttons, A, other, Mode::Pass, now) == buttons && now.other, "anything else of the pad reaches the game and is seen");
			Check(PadAskGate::After(Mode::Pass, now) == Mode::Keep, "and the next A asks again");
		}
		PadAskGate::Seen off;
		(void)pad.Feed(B, A, true, Mode::Off, off);
		Check(!off.other && PadAskGate::After(Mode::Off, off) == Mode::Off, "where nothing is asked, nothing is seen");
	}

	// The question, shared with Enter.
	MenuLayer::Menu menu;
	const MenuPart::Check ask{MenuPart::Check::Kind::Ask, "Level 2? Press again", 5, false};
	const std::vector<std::string> tree{"SkillsTreePanel"}, shut{};
	using Kind = MenuLayer::Acted::Kind;
	auto acted = menu.Asked(1, ask, {}, 1000, false, tree);
	Check(acted.kind == Kind::Say && acted.say == "Level 2? Press again" && menu.Standing(1), "the same words, and it stands");
	Check(!menu.Answerable(1, 5, {}, 1100) && menu.Asked(1, ask, {}, 1100, false, tree).kind == Kind::Done, "too soon answers nothing");
	menu.KeysUp();
	Check(menu.Answerable(1, 5, {}, 2000), "later, the next press would answer it");
	Check(!menu.Answerable(2, 5, {}, 2000), "not about another skill");
	Check(!menu.Answerable(1, 6, {}, 2000), "nor once the skill or the points are others");
	menu.Unask();
	Check(!menu.Standing(1) && !menu.Answerable(1, 5, {}, 2000), "ended by another button, the stick or a trigger");
	(void)menu.Asked(1, ask, {}, 3000, false, tree);
	menu.Over(tree);
	Check(menu.Standing(1), "the window as it was, it stands");
	menu.Over(shut);
	Check(!menu.Standing(1), "closing the window ends it");
	(void)menu.Asked(1, ask, {}, 4000, false, tree);
	(void)menu.Asked(2, ask, {}, 4100, false, tree);
	Check(!menu.Standing(1) && menu.Standing(2), "one question at a time: another skill asks anew");
	menu.KeysUp();
	Check(menu.Asked(2, ask, {}, 5000, false, tree).kind == Kind::Click, "and is answered by its second press");
	Passed();
}
