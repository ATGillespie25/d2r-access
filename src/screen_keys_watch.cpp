#include "screen_keys.h"

namespace D2RAccess::ScreenKeys {
bool Watch::Next(const Look& look, uint64_t now) {
	// The panel's message can come before the update that sees the key.
	const bool changed = look.panels != panels_;
	panels_ = look.panels;
	if (changed || !look.menu) { waiting_ = false; return false; }
	if (look.pressed) {
		waiting_ = true;
		patience_.Begin(now);
		return false;
	}
	if (!waiting_ || !patience_.Over(now)) return false;
	waiting_ = false;
	return true;
}
}
