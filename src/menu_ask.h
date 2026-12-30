#pragma once

#include "click_modifiers.h"
#include "menu_order.h"

#include <cstdint>

// The question a press that can't be taken back is asked first (menu_part.h, Check), and what ends it. There is one at
// a time, the layer's (menu_layer.h): a part only says what to ask. Pure. docs/menus.md
namespace D2RAccess::MenuAsk {
constexpr uint64_t BounceMs = 250; // a second press sooner than this is a switch that bounced, not an answer
// The keys other than the two that press, as they go down.
enum Keys : uint8_t { Shift = 1, Control = 2, Alt = 4, Other = 8 };

class Question {
public:
	enum class Heard : uint8_t {
		Unasked,   // no question stands for this press: it is to be asked
		TooSoon,   // the key has not been up since, or bounced: nothing happens
		Confirmed, // the second press
	};
	void Ask(MenuOrder::Id stop, uint64_t state, ClickModifiers::Keys with, bool more, uint64_t now) {
		*this = {};
		stop_ = stop, state_ = state, with_ = with, more_ = more, at_ = now;
	}
	Heard Answer(MenuOrder::Id stop, uint64_t state, ClickModifiers::Keys with, uint64_t now) {
		if (!Stands(stop) || state != state_ || with.shift != with_.shift || with.control != with_.control || with.alt != with_.alt)
			return Heard::Unasked;
		if (!released_ || now - at_ < BounceMs) return Heard::TooSoon;
		Drop();
		return Heard::Confirmed;
	}
	bool Stands(MenuOrder::Id stop) const { return stop_ != 0 && stop == stop_; }
	bool Pending() const { return stop_ != 0; }
	// Both keys that press are up, so the next press is a press of its own.
	void Released() { released_ = Pending(); }
	// Any other key ends it, but for a modifier the press was asked with: it is part of the answer.
	void Pressed(uint8_t keys) {
		if (with_.shift) keys &= static_cast<uint8_t>(~Shift);
		if (with_.control) keys &= static_cast<uint8_t>(~Control);
		if (with_.alt) keys &= static_cast<uint8_t>(~Alt);
		if (keys) Drop();
	}
	// Whether there are words still to say after the question, and that they were.
	bool More() const { return more_; }
	void Told() { more_ = false; }
	void Drop() { *this = {}; }
private:
	MenuOrder::Id stop_ = 0;
	uint64_t state_ = 0, at_ = 0;
	ClickModifiers::Keys with_{};
	bool released_ = false, more_ = false;
};
}
