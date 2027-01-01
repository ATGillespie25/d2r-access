#pragma once

#include "patience.h"

#include <cstdint>

// A press of a menu's key that was seen by looking at the keyboard, until it is known whether the loader delivers the same
// one. Taken for two, it would click twice. Pure, unit-tested (tests/seen_press_tests.cpp). docs/keyboard-keys.md
namespace D2RAccess {
class SeenPress {
public:
	static constexpr uint64_t GraceMs = 60;  // Policy: how long the loader may take to deliver it
	static constexpr int GraceLooks = 3;     // and as many looks, the one that saw it among them, for a slow update
	static constexpr uint64_t BeforeMs = 150; // Policy: a delivery this long before the look that saw it is of this press

	// `before`: the look before, which saw the key up; `now` itself when there was none.
	void Begin(uint64_t now, uint64_t before) {
		from_ = now > BeforeMs ? now - BeforeMs : 0;
		if (before < from_) from_ = before; // whatever came since then is of this press, however long the update was
		grace_.Begin(now);
	}
	// `at`: when the loader last delivered this key, 0 for never.
	bool Delivered(uint64_t at) const { return at && at >= from_; }
	// Once a look, that of Begin among them: the loader delivers it no more.
	bool Over(uint64_t now) { return grace_.Over(now); }
private:
	uint64_t from_ = 0;
	Patience grace_{GraceLooks, GraceMs};
};
}
