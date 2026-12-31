#include "menu_landing.h"

#include "async_log.h"
#include "game_window.h"
#include "menu_mouse.h"
#include "native_belt_rows.h"
#include "native_list_rows.h"
#include "native_pointer.h"
#include "native_skill_icons.h"
#include "native_tooltips.h"
#include "quest_pane.h"

#include <windows.h>

namespace D2RAccess::MenuLanding {
namespace {
using MenuModel::Entry;
using UiText::Kind;

// The row of the hire list a place is drawn inside: a skill icon is the row's
// child, a price the child of a container in it. Null for anything else.
const Entry* RowAround(const Entry& entry) {
	if (entry.point.width > 0) return nullptr; // a row itself
	uintptr_t widget = entry.widget;
	for (int depth = 0; depth < 3 && widget; ++depth) {
		widget = NativeUi::Parent(widget);
		for (const auto& other : MenuModel::Entries())
			if (other.widget == widget && other.point.width > 0) return &other;
	}
	return nullptr;
}
}

bool Point(const D2RL::PluginContext* context, const Entry& entry, const MenuCursor::Place& place,
	const NativeUi::Rect& rect, bool holding, double sinceTick) {
	const auto* target = MenuCursor::Find(MenuModel::Targets(), entry.widget);
	const uint64_t selection = entry.cells ? MenuModel::Selection(entry, place.anchor, target ? target->grid.height : 1)
		: NativeUi::FocusSelection(entry.widget);
	const uintptr_t owner = NativePointer::Owner(entry.widget);
	POINT before{};
	(void)GameWindow::Pointer(before);
	const bool placed = MenuMouse::Place(rect);
	NativeTooltips::Landed();
	NativeUi::SetCursor({owner ? owner : entry.panel, entry.widget}, selection);
	POINT pointer{};
	(void)GameWindow::Pointer(pointer);
	// The pointer is where it is put at once (MEASURED 2026-09-27). One that has not moved and is
	// not on the point did not go there; one already on it did (2026-11-03: refused after a menu came back).
	const NativeUi::Cell point{rect.x + rect.width / 2, rect.y + rect.height / 2};
	const bool reached = placed && (MenuMouse::Direct() || pointer.x != before.x || pointer.y != before.y || MenuMouse::At(point) || MenuMouse::Answers(point));
	if (!reached) AsyncLog::WarnF(context, "[cursor] the pointer did not go to %s: it is at %ld,%ld and was put on %d,%d; a click is refused",
		entry.name.c_str(), pointer.x, pointer.y, point.x, point.y);
	AsyncLog::InfoF(context, "[cursor] on %s (%s) cell %d,%d rect %d,%d %dx%d holding=%u placed=%u direct=%u pointer %ld,%ld; %.1f ms into the tick",
		entry.name.c_str(), entry.type.c_str(), entry.cells ? place.anchor.x : -1, entry.cells ? place.anchor.y : -1,
		rect.x, rect.y, rect.width, rect.height, holding ? 1u : 0u, placed ? 1u : 0u, MenuMouse::Direct() ? 1u : 0u, pointer.x, pointer.y, sinceTick);
	if (entry.belt) AsyncLog::InfoF(context, "[cursor] belt slot %d; the belt takes the point for slot %d", static_cast<int>(selection),
		NativeBeltRows::SlotAt(entry.widget, {rect.x + rect.width / 2, rect.y + rect.height / 2}));
	// The game sees what is under the pointer only once the mouse moves over it
	// (menu_mouse.h): without the nudge a skill showed no tooltip and took no
	// F-key, and a waypoint was read with the Close button's tooltip.
	if (reached) MenuMouse::Nudge();
	if (const auto skill = NativeSkillIcons::Skill(entry.widget))
		AsyncLog::InfoF(context, "[cursor] skill id=%d \"%s\"", *skill, NativeSkillIcons::Name(entry.widget).c_str());
	return reached;
}

void Choose(const D2RL::PluginContext* context, const Entry& entry, const NativeUi::Rect& rect) {
	// A quest shows what it is about when it is clicked, not when the pointer is over it.
	if (entry.kind == Kind::QuestButton) {
		MenuMouse::ClickAt(rect, MenuMouse::Button::Left);
		QuestPane::Shared().Clicked();
	}
	// A row is chosen as the cursor comes to it: Enter acts on the row the list has chosen, not on the one the pointer
	// is over (READ), and the two have to be the same row for a player who cannot see which is lit. For an icon or a
	// price inside a row it is the row it is drawn in.
	uintptr_t row = entry.widget;
	auto places = NativeListRows::Of(row);
	if (const Entry* around = places ? nullptr : RowAround(entry)) places = NativeListRows::Of(row = around->widget);
	if (!places || places->chosen == places->row) return;
	if (NativeListRows::Choose(row)) AsyncLog::InfoF(context, "[cursor] row %d is chosen as the cursor comes to %s; the list had %d",
		places->row, entry.name.c_str(), places->chosen);
	else AsyncLog::WarnF(context, "[cursor] the list did not choose row %d as the cursor came to %s; it had %d", places->row, entry.name.c_str(), places->chosen);
}
}
