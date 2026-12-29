#pragma once

#include <utility>

// Ctrl, Shift and Alt for a click that comes after the key that asked for it. The click goes out some 90 ms after the press,
// once the game has seen the pointer (menu_mouse.h), and the game asks for the keys as the button goes down (READ, 3.4.95041:
// a grid's mouse handler at 0x2C7540 asks 0x120A100 for 0x11). SEEN 2026-12-27: Ctrl+A held 80 ms was a plain click, which
// takes the item in hand; 120 ms and longer dropped it. So a key let go of too soon is held down for the game until the
// button is up. Pure, unit-tested (tests/click_modifiers_tests.cpp); MenuMouse presses the keys.
namespace D2RAccess::ClickModifiers {
struct Keys {
	bool shift = false, control = false, alt = false;
	bool Any() const { return shift || control || alt; }
	bool operator==(const Keys&) const = default;
};
constexpr Keys Both(const Keys& a, const Keys& b) { return {a.shift || b.shift, a.control || b.control, a.alt || b.alt}; }

class Loan {
public:
	// Every update from the asking to the release, and once more right before the button goes down. `held`: what the
	// keyboard says is down, ours included. What to press now.
	Keys Press(const Keys& wanted, const Keys& held) {
		const Keys missing{wanted.shift && !held.shift, wanted.control && !held.control, wanted.alt && !held.alt};
		lent_ = Both(lent_, missing);
		return missing;
	}
	// The button is up, or the click is not to be: what to let go of, once. The player's own keys are left alone.
	Keys GiveBack() { return std::exchange(lent_, {}); }
private:
	Keys lent_;
};
}
