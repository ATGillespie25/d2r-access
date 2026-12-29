#include "click_modifiers.h"
#include "test_support.h"

#include <cstdint>

using namespace D2RAccess;
using namespace ClickModifiers;

namespace {
constexpr uint64_t Step = 16, DownMs = 92, UpMs = 140; // as the log has them: the button goes down some 90 ms after the key

// Ctrl with a click, let go `after` the press; what the game is told.
struct Click {
	Loan loan;
	bool finger = true, ours = false; // who holds Ctrl
	int pressed = 0, released = 0;
	bool atDown = false, atUp = false, after = false;

	Keys Held() const { return {.control = finger || ours}; }
	void Hold() {
		const Keys press = loan.Press({.control = true}, Held());
		Check(!press.shift && !press.alt, "only what was asked for");
		if (press.control) { ours = true; ++pressed; }
	}
	explicit Click(uint64_t letGo) {
		for (uint64_t ms = 0; ms < 400; ms += Step) {
			finger = ms < letGo;
			if (ms >= UpMs) {
				if (ms < UpMs + Step) {
					atUp = Held().control;
					if (loan.GiveBack().control) { ours = false; ++released; }
				}
				continue;
			}
			Hold();
			if (ms >= DownMs && ms < DownMs + Step) atDown = Held().control;
		}
		after = Held().control;
	}
};
}

int main() {
	for (const uint64_t letGo : {uint64_t{16}, uint64_t{80}, uint64_t{120}}) {
		const Click click(letGo);
		Check(click.atDown && click.atUp, "however short the press, the game sees Ctrl as the button goes down and up");
		Check(click.pressed == 1 && click.released == 1, "it is held for the player once, and let go again");
		Check(!click.after, "and is not left down");
	}
	const Click held(400);
	Check(held.atDown && held.pressed == 0 && held.released == 0, "held long enough, nothing is pressed or let go for the player");
	Loan loan;
	Check(!loan.Press({}, {}).Any() && !loan.GiveBack().Any(), "a plain click asks for no key");
	Check(loan.Press({.shift = true, .alt = true}, {.shift = true}) == Keys{.alt = true}, "each key is its own");
	Check(loan.GiveBack() == Keys{.alt = true} && !loan.GiveBack().Any(), "a click given up lets go of what was held for it, once");
	Check(Both({.shift = true}, {.control = true}) == Keys{.shift = true, .control = true}, "the binding's key and one held with it count together");
	Passed();
}
