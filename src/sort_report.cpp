#include "sort_report.h"

#include "async_log.h"
#include "item_lists.h"
#include "menu_model.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <algorithm>
#include <string>
#include <vector>

#include <windows.h>

namespace D2RAccess::SortReport {
namespace {
// Guess: a grid the game has not changed by then was in order already.
constexpr uint64_t SettledMs = 500;

uintptr_t g_grid = 0;
uint64_t g_since = 0;
std::vector<GridJump::Item> g_before;

const GridJump::Grid* GridOf(uintptr_t widget) {
	const auto* target = MenuCursor::Find(MenuModel::Targets(), widget);
	return target && target->grid.width > 0 ? &target->grid : nullptr;
}
bool Same(const std::vector<GridJump::Item>& a, const std::vector<GridJump::Item>& b) {
	return std::ranges::equal(a, b, [](const GridJump::Item& x, const GridJump::Item& y) {
		return x.x == y.x && x.y == y.y && x.width == y.width && x.height == y.height; });
}
}

void Asked(uintptr_t grid, uint64_t now) {
	const auto* found = GridOf(grid);
	g_grid = found ? grid : 0;
	g_since = now;
	if (found) g_before = found->items;
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	if (!g_grid) return;
	const auto* grid = GridOf(g_grid);
	if (!grid) { Forget(); return; }
	if (Same(grid->items, g_before) && now - g_since < SettledMs) return;
	const std::string text = std::string(Strings::Current().sorted) + ". " + ItemLists::RoomWords(*grid);
	AsyncLog::InfoF(context, "[items] sorted -> \"%s\"", text.c_str());
	ScreenReader::Lead(text);
	Forget();
}

void Forget() {
	g_grid = 0;
	g_before.clear();
}
bool Owes() { return g_grid && GetTickCount64() < g_since + SettledMs; }
}
