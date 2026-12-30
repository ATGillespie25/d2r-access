#include "menu_arrow_log.h"

#include "async_log.h"
#include "menu_model.h"

#include <cstdio>
#include <string>

namespace D2RAccess::MenuArrowLog {
namespace {
std::string Called(const MenuCursor::Place& place) {
	const auto* entry = MenuModel::EntryOf(place.widget);
	if (!entry) return "nothing";
	if (!entry->cells) return entry->name;
	char cell[32]{};
	std::snprintf(cell, sizeof cell, " cell %d,%d", place.anchor.x, place.anchor.y);
	return entry->name + cell;
}
}

void Step(const D2RL::PluginContext* context, GridJump::Direction direction, const MenuCursor::Place& from,
	const MenuCursor::Place& to, const char* why) {
	AsyncLog::InfoF(context, "[cursor] arrow %s: %s -> %s, %s", MenuCursor::Describe(direction), Called(from).c_str(),
		Called(to).c_str(), why);
}
}
