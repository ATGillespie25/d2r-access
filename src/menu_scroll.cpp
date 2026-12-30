#include "menu_scroll.h"

#include "async_log.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <algorithm>
#include <cstdlib>

namespace D2RAccess::MenuScroll {
namespace {
// Policy, not game constants.
constexpr int ScrollStuck = 3; // wheels that move nothing before a row is given up on
constexpr int MaxNotches = 12; // the most the wheel is turned at once

struct Scrolling { MenuCursor::Place place; int beyond = 0, notches = 0, stuck = 0; };
Scrolling g_scrolling;
}

void Bring(const MenuCursor::Place& row) { if (g_scrolling.place != row) g_scrolling = {row}; }
void Forget() { g_scrolling = {}; }
const MenuCursor::Place& Row() { return g_scrolling.place; }

// One notch to see how far a notch goes, then as many as the rest takes. Not every list goes as far as its rows are apart.
bool Turned(const D2RL::PluginContext* context) {
	auto& scroll = g_scrolling;
	const auto* row = MenuCursor::Find(MenuModel::Targets(), scroll.place.widget);
	if (!row) { scroll = {}; return false; }
	const int beyond = MenuCursor::Beyond(*row);
	if (!beyond) return true;
	const auto* name = MenuModel::EntryOf(row->widget)->name.c_str();
	const int moved = std::abs(scroll.beyond - beyond);
	if (scroll.notches && !moved && ++scroll.stuck >= ScrollStuck) {
		AsyncLog::WarnF(context, "[cursor] scroll: %s stays %d pixels out of view", name, beyond);
		ScreenReader::Speak(Strings::Current().unavailable, true);
		scroll = {};
		return false;
	}
	const int perNotch = scroll.notches && moved ? std::max(1, moved / std::abs(scroll.notches)) : 0;
	const int notches = perNotch ? std::clamp((std::abs(beyond) + perNotch - 1) / perNotch, 1, MaxNotches) : 1;
	scroll.beyond = beyond;
	scroll.notches = beyond > 0 ? -notches : notches;
	const auto& frame = row->frame;
	AsyncLog::InfoF(context, "[cursor] scroll: %s lies %d pixels out of view; %d notches", name, beyond, scroll.notches);
	MenuMouse::WheelAt({frame.x, frame.y, frame.width, frame.height}, scroll.notches);
	return false;
}
}
