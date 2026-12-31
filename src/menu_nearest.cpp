#include "menu_nearest.h"

#include "async_log.h"
#include "menu_answer.h"
#include "menu_arrow_log.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "native_ui.h"

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::MenuNearest {
namespace {
using GridJump::Direction;
using MenuCursor::Target;
using MenuModel::Entries;
using MenuModel::EntryOf;
using MenuModel::Targets;
using UiText::Kind;

constexpr std::string_view Recycling = "Recycling"; // a list that keeps only the rows in view
constexpr size_t MaxPath = 64; // steps kept; older ones are forgotten

std::optional<MenuCursor::Rect> g_statButton; // where the "+" of an attribute the cursor is on stands
// A step past the edge of a list that keeps only the rows in view: the wheel turned one notch,
// to see whether more comes. `beyond` is where the step goes if nothing does.
struct Waiting { bool on = false; Direction direction = Direction::Down; Place beyond; uintptr_t group = 0; std::string rows; };
Waiting g_edge;
MenuAnswer::ListTurn g_turn; // of the list of g_edge
// The arrow steps made, each kept as its way back: the opposite arrow retraces them (menu-arrow-return).
std::vector<MenuCursor::Link> g_path;
struct Made { MenuCursor::Link back; bool retraced = false; };
Made g_made; // the step last given out
int g_beltRows = 0; // the rows of the belt when the menu was last read, 0 with no belt in it
std::atomic<bool> g_arrowReturn{false};

// The place that holds the game's own focus: the character the list has chosen, not D2RLoader's
// notification button drawn above the list, the topmost place (2026-11-03). Empty when none does.
Place Focused() {
	uintptr_t widget = NativeUi::CurrentFocus().widget;
	for (int depth = 0; widget && depth < MenuModel::MaxDepth; ++depth, widget = NativeUi::Parent(widget))
		for (const auto& target : Targets())
			if (target.widget == widget) return target.grid.width > 0 ? Place{} : Place{widget, {}, {}};
	return {};
}

// What a list's rows say now, to tell a list the wheel moved from one that is at its end.
std::string RowWords(uintptr_t group) {
	std::string words;
	for (size_t i = 0; i < Targets().size(); ++i)
		if (Targets()[i].group == group) words += MenuModel::Name(Entries()[i], {}) + '\n';
	return words;
}

// True for a place in a list that keeps only the rows in view, whose next row exists only once
// the wheel has brought it in. The dropdown's list is one (13 slots, dropdown_popup.cpp).
bool Recycles(const Target& row) {
	const auto* entry = EntryOf(row.widget);
	return entry && entry->view && row.frame.width > 0
		&& (NativeUi::Classify(entry->view).name.find(Recycling) != std::string::npos || MenuModel::Cover() == MenuModel::DropdownList);
}
}

Place Entrance() {
	// Not the game's focus on a branch of the skill tree, which need not be the one that shows.
	if (const auto focused = Focused(); focused.widget) {
		const auto* entry = EntryOf(focused.widget);
		const auto* row = entry ? MenuCursor::Find(Targets(), focused.widget) : nullptr;
		if (!row || !row->aside || entry->kind != UiText::Kind::TabButton) return focused;
	}
	uintptr_t tried = 0;
	for (size_t i = Entries().size(); i-- > 0;) {
		const uintptr_t panel = Entries()[i].panel;
		if (panel == tried || Entries()[i].belt) continue;
		tried = panel;
		std::vector<Target> own;
		for (size_t j = 0; j < Entries().size(); ++j)
			if (Entries()[j].panel == panel && !Targets()[j].aside) own.push_back(Targets()[j]);
		if (const auto place = MenuCursor::First(own); place.widget) return place;
	}
	return MenuCursor::First(Targets());
}

Place Settle(const Place& back, const Place& now, bool holding, bool changed) {
	auto place = MenuCursor::Settle(Targets(), back, holding);
	if (!place.widget) place = MenuCursor::Settle(Targets(), now, holding);
	// The last point spent takes every "+" with it: the cursor stays on that attribute's row.
	if (!place.widget && !changed && g_statButton) place = MenuCursor::OnRow(Targets(), *g_statButton);
	return place;
}

Belt FollowBelt(Place& at) {
	bool moved = false;
	int rows = 0;
	for (size_t i = 0; i < Entries().size(); ++i) {
		if (!Entries()[i].belt) continue;
		rows = Targets()[i].grid.height;
		if (g_beltRows && rows != g_beltRows && at.widget == Entries()[i].widget) {
			at.anchor.y += rows - g_beltRows;
			at.travel.y += rows - g_beltRows;
			moved = true;
		}
	}
	return {std::exchange(g_beltRows, rows) != rows, moved};
}

void Landed(const Place& at) {
	const auto* target = MenuCursor::Find(Targets(), at.widget);
	g_statButton = target && NativeUi::Classify(at.widget).kind == Kind::StatButton ? std::optional(target->rect) : std::nullopt;
}

Step Arrow(const D2RL::PluginContext* context, uint64_t now, const Place& at, Direction direction, bool holding) {
	auto links = MenuModel::Links();
	Place back;
	if (!g_arrowReturn.load()) g_path.clear();
	else if (!g_path.empty() && g_path.back().direction == direction && (back = MenuCursor::Settle(Targets(), g_path.back().to, holding)).widget)
		links.push_back({g_path.back().from, back, direction});
	MenuCursor::Reason reason{};
	auto next = MenuCursor::Move(Targets(), at, direction, holding, links, &reason);
	const char* why = back.widget && next == back ? "retraces the last step" : MenuCursor::Describe(reason);
	// A bar of tabs is come to on the open tab, wherever the step came from.
	if (const auto* bar = next.widget != at.widget ? EntryOf(next.widget) : nullptr; bar && bar->kind == Kind::Tabs && bar->cells)
		if (const int open = NativeUi::SelectedTab(bar->widget); open >= 0) next = {bar->widget, {open, 0}, {open, 0}};
	// Past the edge of a list that keeps only the rows in view, more may come.
	const auto* row = MenuCursor::Find(Targets(), at.widget);
	const auto* to = MenuCursor::Find(Targets(), next.widget);
	const bool upright = direction == Direction::Up || direction == Direction::Down;
	if (row && upright && row->group && (next == at || !to || to->group != row->group) && Recycles(*row)) {
		g_edge = {true, direction, next, row->group, RowWords(row->group)};
		g_turn.Begin(g_edge.rows, now);
		MenuArrowLog::Step(context, direction, at, at, "past the edge of its list, which scrolls first");
		const auto& frame = row->frame;
		AsyncLog::InfoF(context, "[cursor] scroll: past the edge of the list, one notch %s", direction == Direction::Up ? "up" : "down");
		MenuMouse::WheelAt({frame.x, frame.y, frame.width, frame.height}, direction == Direction::Up ? 1 : -1);
		return {Outcome::Scrolls, at};
	}
	MenuArrowLog::Step(context, direction, at, next, next == at ? MenuCursor::Describe(MenuCursor::Reason::Nowhere) : why);
	if (next == at) return {Outcome::Stays, at};
	g_made = {{next, at, MenuCursor::Opposite(direction)}, back.widget && next == back};
	return {Outcome::Moves, next};
}

void Stepped() {
	if (!g_arrowReturn.load()) return;
	if (g_made.retraced) {
		g_path.pop_back();
		return;
	}
	if (g_path.size() >= MaxPath) g_path.erase(g_path.begin());
	g_path.push_back(g_made.back);
}

Step List(const D2RL::PluginContext* context, const Place& at, int delta) {
	const auto next = MenuCursor::ListStep(Targets(), at, delta);
	AsyncLog::InfoF(context, "[cursor] %s on the list: %zu listed", delta > 0 ? "next" : "previous", MenuCursor::List(Targets()).size());
	return !next.widget || next == at ? Step{Outcome::Stays, at} : Step{Outcome::Moves, next};
}

bool AtEdge() { return g_edge.on; }
bool Turned(uint64_t now) { return g_edge.on && g_turn.Look(RowWords(g_edge.group), now) != MenuAnswer::ListTurn::Answer::Waits; }

// Rows that changed are stepped on, by the same step made again; rows that did not mean the list ended, and the step
// goes where it was going.
Edge Edged(const D2RL::PluginContext* context, const Place& at) {
	const Waiting edge = std::exchange(g_edge, {});
	if (RowWords(edge.group) == edge.rows) {
		MenuArrowLog::Step(context, edge.direction, at, edge.beyond, "the list ended");
		return {{edge.beyond == at ? Outcome::Stays : Outcome::Moves, edge.beyond}};
	}
	const auto next = MenuCursor::Move(Targets(), at, edge.direction, false, MenuModel::Links());
	const auto* to = MenuCursor::Find(Targets(), next.widget);
	if (to && to->group == edge.group && next != at) {
		MenuArrowLog::Step(context, edge.direction, at, next, "a row the list brought in");
		return {{Outcome::Moves, next}};
	}
	MenuArrowLog::Step(context, edge.direction, at, at, "the list's rows changed under the cursor");
	return {{Outcome::Stays, at}, true};
}

void ForgetPath() { g_path.clear(); }
void Forget() {
	g_path.clear();
	g_edge = {};
}
void Reset() {
	Forget();
	g_beltRows = 0;
	g_statButton.reset();
}
bool ArrowReturn() { return g_arrowReturn.load(); }
void SetArrowReturn(bool on) { g_arrowReturn = on; }
}
