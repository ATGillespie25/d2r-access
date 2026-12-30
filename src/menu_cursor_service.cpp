#include "menu_cursor_service.h"

#include "async_log.h"
#include "click_words.h"
#include "cursor_voice.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "hire_stats.h"
#include "inventory_cursor.h"
#include "item_hand_reader.h"
#include "localization.h"
#include "menu_arrow_log.h"
#include "menu_arrival.h"
#include "menu_controls.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "menu_order_service.h"
#include "modal_reader.h"
#include "native_belt_rows.h"
#include "native_class_choice.h"
#include "native_ground_items.h"
#include "native_list_rows.h"
#include "native_memory.h"
#include "native_skill_icons.h"
#include "native_pointer.h"
#include "native_tooltips.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "place_here.h"
#include "screen_reader.h"
#include "skill_list_hand.h"
#include "speech_strings.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

namespace D2RAccess::MenuCursorService {
namespace {
using GridJump::Direction;
using MenuCursor::Place;
using MenuCursor::Target;
using UiText::Kind;
using MenuModel::Clock;
using MenuModel::DropdownList;
using MenuModel::Entries;
using MenuModel::Entry;
using MenuModel::EntryOf;
using MenuModel::Links;
using MenuModel::Ms;
using MenuModel::Name;
using MenuModel::PointerRect;
using MenuModel::Selection;
using MenuModel::Targets;

// Policy, not game constants.
constexpr uint64_t SettleMs = 90;       // from a move of the pointer to a tooltip taken as the new place's
constexpr uint64_t RefreshMs = 250;     // how often the open menu is looked at again
constexpr uint64_t TitleMs = 1200;      // what a tab is called is heard before the cursor names its first place
constexpr uint64_t RowPairMs = 400;     // guess: a click on a row this soon after another is the second of the two that act on it
constexpr int ScrollStuck = 3;          // wheels that move nothing before a row is given up on
constexpr int MaxNotches = 12;          // the most the wheel is turned at once
constexpr uint64_t RefreshShare = 6;    // a long menu is looked at again less often: never more than a sixth of the time

constexpr std::string_view Recycling = "Recycling"; // a list that keeps only the rows in view
constexpr std::string_view DeletePanel = "DeleteCharacterModal";

std::optional<MenuCursor::Rect> g_statButton; // where the "+" of an attribute the cursor is on stands
// A row on its way into view. The wheel goes on until the row is in, and the cursor lands on it then.
struct Scrolling { Place place; int beyond = 0, notches = 0, stuck = 0; };
Scrolling g_scrolling;
// A step past the edge of a list that keeps only the rows in view: the wheel turned one notch,
// to see whether more comes. `beyond` is where the step goes if nothing does.
struct Edge { bool on = false; Direction direction = Direction::Down; Place beyond; uintptr_t group = 0; std::string rows; };
Edge g_edge;
// Where the cursor stood when a panel covered it, to go back to when that panel closes.
struct Covered { std::string by; Place place; bool moved = false; };
std::vector<Covered> g_covered;
std::string g_deleting;     // the character the delete button was pressed for, until its modal opens
// The arrow steps made, each kept as its way back: the opposite arrow retraces them (menu-arrow-return).
std::vector<MenuCursor::Link> g_path;
constexpr size_t MaxPath = 64; // steps kept; older ones are forgotten
std::string g_menu;         // the open panels by name, to tell one menu from the next
Place g_place;
bool g_engaged = false;     // the cursor is the keyboard's; false while a pad has the menu
bool g_holding = false;     // an item was in hand when the pointer was last placed
bool g_landed = false;      // the pointer went to where the cursor is
uint64_t g_refreshAt = 0;
size_t g_things = 0;        // how many things the menu had when they were last listed in the log
uint64_t g_thingsLogged = 0;
NativeUi::Cell g_client{0, 0}; // client size last logged in Census
bool g_parkOwed = false;    // the cursor put the pointer somewhere, and play has not parked it yet
bool g_entered = false;     // the cursor is where the menu was entered, and no key has moved it
bool g_moved = false;       // see Moved: a tab turned enters its page anew, and is a key all the same
int g_beltRows = 0;         // the rows of the belt when the menu was last read, 0 with no belt in it
// The last click that went to a row of a list that tells choosing from acting.
struct RowClick { uintptr_t widget = 0; uint64_t at = 0; };
RowClick g_rowClicked;
MenuArrival::Wait g_arrival; // the main menu is still coming in, and the cursor waits for the character list
std::string g_name, g_panel; // the control the cursor is on and its panel, by name
uint64_t g_titleUntil = 0;  // until then the cursor waits to land: what the menu is called is being said

Clock::time_point g_tickStart;     // when this tick of the menu began
bool g_logBuild = false;           // the next build is a key's, and is logged whatever it costs
uint64_t g_buildLogged = 0;        // when a build was last logged for being slow
constexpr double SlowBuildMs = 10; // a build this slow is logged, at most once a second
// Ctrl+S `menu-arrow-return`, off: the opposite arrow undoes the step just made (a tester, 2026-12-08).
std::atomic<bool> g_arrowReturn{false};

PlaceSpeech::Place Here() { return PlaceSpeech::PlaceOf({0, g_place.widget}); }

// The row of the hire list a place is drawn inside: a skill icon is the row's
// child, a price the child of a container in it. Null for anything else.
const Entry* RowAround(const Entry& entry) {
	if (entry.point.width > 0) return nullptr; // a row itself
	uintptr_t widget = entry.widget;
	for (int depth = 0; depth < 3 && widget; ++depth) {
		widget = NativeUi::Parent(widget);
		for (const auto& other : Entries())
			if (other.widget == widget && other.point.width > 0) return &other;
	}
	return nullptr;
}

// `named`: a reader has named the place already.
bool Land(const D2RL::PluginContext* context, uint64_t now, const Place& place, bool named = false) {
	const auto* entry = EntryOf(place.widget);
	if (!entry) return false;
	// A row out of view is scrolled in first; the pointer goes to it once it is there.
	if (const auto* row = MenuCursor::Find(Targets(), place.widget); row && MenuCursor::Beyond(*row) != 0) {
		if (g_scrolling.place != place) g_scrolling = {place};
		return true;
	}
	g_scrolling = {};
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	const auto rect = PointerRect(*entry, place, holding);
	if (!rect) {
		AsyncLog::WarnF(context, "[cursor] no rectangle for %s (%s); the cursor stays", entry->name.c_str(), entry->type.c_str());
		return false;
	}
	const auto* target = MenuCursor::Find(Targets(), entry->widget);
	g_statButton = target && NativeUi::Classify(entry->widget).kind == Kind::StatButton ? std::optional(target->rect) : std::nullopt;
	const uint64_t selection = entry->cells ? Selection(*entry, place.anchor, target ? target->grid.height : 1)
		: NativeUi::FocusSelection(entry->widget);
	const uintptr_t owner = NativePointer::Owner(entry->widget);
	g_place = place;
	g_name = entry->name;
	g_panel = NativeWidgets::ReadName(entry->panel);
	g_holding = holding;
	CursorVoice::SetSaid({});
	POINT before{};
	(void)GetCursorPos(&before);
	const bool placed = MenuMouse::Place(*rect);
	NativeTooltips::Discard(now + SettleMs);
	NativeUi::SetCursor({owner ? owner : entry->panel, entry->widget}, selection);
	PlaceSpeech::Shared().Landed(Here(), named);
	POINT pointer{};
	(void)GetCursorPos(&pointer);
	// The pointer is where it is put at once (MEASURED 2026-09-27). One that has not moved and is
	// not on the point did not go there; one already on it did (2026-11-03: refused after a menu came back).
	const NativeUi::Cell point{rect->x + rect->width / 2, rect->y + rect->height / 2};
	g_landed = placed && (MenuMouse::Direct() || pointer.x != before.x || pointer.y != before.y || MenuMouse::At(point) || MenuMouse::Answers(point));
	if (g_landed) g_parkOwed = true; // the pointer is the cursor's until play takes it off the world
	else AsyncLog::WarnF(context, "[cursor] the pointer did not go to %s: it is at %ld,%ld and was put on %d,%d; a click is refused",
		entry->name.c_str(), pointer.x, pointer.y, point.x, point.y);
	AsyncLog::InfoF(context, "[cursor] on %s (%s) cell %d,%d rect %d,%d %dx%d holding=%u placed=%u direct=%u pointer %ld,%ld; %.1f ms into the tick",
		entry->name.c_str(), entry->type.c_str(), entry->cells ? place.anchor.x : -1, entry->cells ? place.anchor.y : -1,
		rect->x, rect->y, rect->width, rect->height, holding ? 1u : 0u, placed ? 1u : 0u, MenuMouse::Direct() ? 1u : 0u, pointer.x, pointer.y,
		Ms(g_tickStart, Clock::now()));
	if (entry->belt) AsyncLog::InfoF(context, "[cursor] belt slot %d; the belt takes the point for slot %d", static_cast<int>(selection),
		NativeBeltRows::SlotAt(entry->widget, {rect->x + rect->width / 2, rect->y + rect->height / 2}));
	// The game sees what is under the pointer only once the mouse moves over it
	// (menu_mouse.h): without the nudge a skill showed no tooltip and took no
	// F-key, and a waypoint was read with the Close button's tooltip.
	if (g_landed) MenuMouse::Nudge();
	if (const auto skill = NativeSkillIcons::Skill(entry->widget))
		AsyncLog::InfoF(context, "[cursor] skill id=%d \"%s\"", *skill, NativeSkillIcons::Name(entry->widget).c_str());
	std::string name = Name(*entry, place);
	// In a set order an unavailable control keeps its stop, and says so here too when no reader does.
	if (MenuOrderService::Holds() && (NativeUi::Enabled(entry->widget) == false || NativeUi::ButtonDisabled(entry->widget) == true))
		name += std::string(", ") + Strings::Current().unavailable;
	CursorVoice::Expect(now, name);
	// No reader names a class or a row of an open dropdown (MEASURED 2026-09-27):
	// waiting for one only left them silent, so they are named at once. Nor a
	// skill icon or a gold line of the hire list: left to the wait they were
	// called "Skill2" and "YourGoldTooltipWidget" (MEASURED 2026-09-30).
	if (NativeClassChoice::IsFigure(entry->widget) || g_menu.starts_with(DropdownList)
		|| !HireStats::Said(entry->widget, entry->panel).empty()) {
		AsyncLog::InfoF(context, "[cursor] said at once \"%s\"", name.c_str());
		CursorVoice::Say(Here(), name);
		CursorVoice::Settled();
	}
	// A quest shows what it is about when it is clicked, not when the pointer is over it.
	if (entry->kind == Kind::QuestButton) MenuMouse::ClickAt(*rect, MenuMouse::Button::Left);
	// A row that one click chooses is chosen as the cursor comes to it: Enter
	// acts on the row the list has chosen, not on the one the pointer is over
	// (READ), and the two have to be the same row for a player who cannot see
	// which is lit. A row that is chosen already is not clicked again: a second
	// click within half a second would act on it.
	if (const auto places = NativeListRows::Of(entry->widget); places && places->chosen != places->row && g_landed) {
		AsyncLog::InfoF(context, "[cursor] row %d is chosen as the cursor comes to it; the list had %d", places->row, places->chosen);
		MenuMouse::ClickAt(*rect, MenuMouse::Button::Left);
		g_rowClicked = {entry->widget, now};
	} else if (const Entry* row = g_landed ? RowAround(*entry) : nullptr) {
		// An icon or a price inside a row: the row it is drawn in is chosen too,
		// by a click on the row's own place, and the pointer goes back to the icon.
		if (const auto around = NativeListRows::Of(row->widget); around && around->chosen != around->row) {
			AsyncLog::InfoF(context, "[cursor] row %d is chosen as the cursor comes to %s inside it; the list had %d",
				around->row, entry->name.c_str(), around->chosen);
			MenuMouse::ClickAt(row->point, MenuMouse::Button::Left, *rect);
			g_rowClicked = {row->widget, now};
		}
	}
	return true;
}

// The place that holds the game's own focus: the character the list has chosen, not D2RLoader's
// notification button drawn above the list, the topmost place (2026-11-03). Empty when none does.
Place Focused() {
	uintptr_t widget = NativeUi::CurrentFocus().widget;
	for (int depth = 0; widget && depth < MenuModel::MaxDepth; ++depth, widget = NativeUi::Parent(widget))
		for (const auto& target : Targets())
			if (target.widget == widget) return target.grid.width > 0 ? Place{} : Place{widget, {}, {}};
	return {};
}

// Where a menu is entered: the game's own focus, or else the first thing of the panel opened
// last that has one; its way out and the loader's buttons only if nothing else is there.
Place GamesEntrance() {
	if (const auto focused = Focused(); focused.widget) return focused;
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

Place Entrance() { return MenuOrderService::Entrance(GamesEntrance()); }

// Where the cursor is, again, in a menu of a set order: the words last said of it, or its name.
std::string Words() {
	const auto* entry = EntryOf(g_place.widget);
	if (!entry) return {};
	const auto said = PlaceSpeech::Shared().Words(Here());
	return said.empty() ? Name(*entry, g_place) : std::string(said);
}

void Repeat(const D2RL::PluginContext* context, uint64_t now) {
	if (MenuOrderService::Holds() && g_engaged && g_place.widget) {
		const std::string words = Words();
		CursorVoice::Settled();
		PlaceSpeech::Shared().Again(Here());
		CursorVoice::Say(Here(), words);
		return;
	}
	const std::string& said = CursorVoice::Said();
	AsyncLog::InfoF(context, "[cursor] say again: %s", said.empty() ? "asked of the readers" : "the cursor's own words");
	if (g_engaged && g_place.widget) PlaceSpeech::Shared().Again(Here());
	if (!said.empty()) { ScreenReader::Speak(said, true); return; }
	GameTextReader::RequestRepeat();
	// Before a game that reader does not run: the focus reader says the control again.
	if (!GameSession::Now().ready) FocusTracker::Reannounce();
	// A reader with nothing to say again leaves the place to be named here.
	if (const auto* entry = g_engaged ? EntryOf(g_place.widget) : nullptr) CursorVoice::Expect(now, Name(*entry, g_place));
}

// A key in a menu of a set order, from where the cursor is.
void Ordered(const D2RL::PluginContext* context, uint64_t now, MenuOrder::Key key, bool held) {
	const auto result = MenuOrderService::Press(context, g_place, key, held);
	if (result.outcome == MenuOrder::Outcome::Moved) (void)Land(context, now, result.to);
	else if (result.outcome != MenuOrder::Outcome::Silent) Repeat(context, now);
}

// A panel that took the menu over is noted with where the cursor stood, and when it is gone
// that place is given back.
Place Uncovered() {
	const auto& open = PanelState::OpenPanels();
	const std::string& cover = MenuModel::Cover();
	if (!cover.empty() && std::none_of(g_covered.begin(), g_covered.end(), [&cover](const Covered& covered) { return covered.by == cover; }))
		g_covered.push_back({cover, g_place, g_moved});
	Place place;
	while (!g_covered.empty() && std::find(open.begin(), open.end(), g_covered.back().by) == open.end()) {
		place = g_covered.back().place;
		g_moved = g_covered.back().moved;
		g_covered.pop_back();
	}
	return place;
}

// With its modal, what the modal does not say: whose deletion it is, and that A is held on Yes.
void SayDeletion(const D2RL::PluginContext* context) {
	if (g_deleting.empty() || !g_menu.starts_with(DeletePanel)) return;
	char phrase[192]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().deleteHold, g_deleting.c_str());
	AsyncLog::InfoF(context, "[cursor] the delete button was pressed for \"%s\"", g_deleting.c_str());
	ScreenReader::Speak(phrase, false);
	g_deleting.clear();
}

// The main menu's links are opened again as the character list comes: the control a key brought the cursor to, by name.
Place MovedTo() {
	if (!g_moved || !MenuArrival::InShell(g_panel)) return {};
	for (const auto& entry : Entries())
		if (!entry.cells && entry.name == g_name && NativeWidgets::ReadName(entry.panel) == g_panel) return {entry.widget, {}, {}};
	return {};
}

// What a list's rows say now, to tell a list the wheel moved from one that is at its end.
std::string RowWords(uintptr_t group) {
	std::string words;
	for (size_t i = 0; i < Targets().size(); ++i)
		if (Targets()[i].group == group) words += Name(Entries()[i], {}) + '\n';
	return words;
}

// True for a place in a list that keeps only the rows in view, whose next row exists only once
// the wheel has brought it in. The dropdown's list is one (13 slots, dropdown_popup.cpp).
bool Recycles(const Target& row) {
	const auto* entry = EntryOf(row.widget);
	return entry && entry->view && row.frame.width > 0
		&& (NativeUi::Classify(entry->view).name.find(Recycling) != std::string::npos || g_menu.starts_with(DropdownList));
}

}

void Release(const D2RL::PluginContext* context, const char* reason) {
	if (g_engaged && context) AsyncLog::InfoF(context, "[cursor] released: %s", reason);
	g_engaged = false;
	ClickWords::SetKeyboard(false);
	ModalReader::SetKeyMenu(false);
	g_landed = false;
	g_place = {};
	g_path.clear();
	g_scrolling = {};
	g_edge = {};
	g_covered.clear();
	MenuOrderService::Forget();
	g_entered = g_moved = false;
	g_menu.clear();
	g_client = {0, 0};
	CursorVoice::Forget();
	g_titleUntil = 0;
	g_arrival = {};
	SkillListHand::Reset();
	MenuControls::Forget();
	PlaceSpeech::Shared().Forget();
	g_rowClicked = {};
	NativeUi::ClearCursor();
}

bool Park(const D2RL::PluginContext* context) {
	const auto rest = MenuMouse::BottomCorner();
	if (!rest.width) return false;
	AsyncLog::InfoF(context, "[cursor] play goes on: the pointer to the corner %d,%d", rest.x, rest.y);
	MenuMouse::PlaceAfter(rest);
	g_parkOwed = false;
	return true;
}

void Refresh(const D2RL::PluginContext* context, uint64_t now) {
	const auto checks = NativeMemory::Checks();
	const auto start = Clock::now();
	const std::string menu = MenuModel::Build(context);
	const double took = Ms(start, Clock::now());
	g_refreshAt = now + std::max(RefreshMs, static_cast<uint64_t>(took) * RefreshShare);
	if (g_logBuild || (took >= SlowBuildMs && now - g_buildLogged >= 1000)) {
		if (!g_logBuild) g_buildLogged = now;
		const auto after = NativeMemory::Checks();
		const auto& cost = MenuModel::Cost();
		AsyncLog::InfoF(context, "[cursor] read the menu again%s in %.1f ms: walk %.1f ms (grids %.1f ms, %d cells), thin %.1f ms, "
			"mend %.1f ms; %llu page checks taking %.1f ms; %zu places", g_logBuild ? " for a key" : "", took, cost.walk,
			cost.grids, cost.cells, cost.thin, cost.mend, static_cast<unsigned long long>(after.count - checks.count),
			after.ms - checks.ms, Targets().size());
	}
	g_logBuild = false;
	const bool changed = menu != g_menu;
	g_menu = menu;
	const bool recounted = MenuOrderService::Read(context);
	SkillListHand::Watch(context, now, menu);
	const Place back = Uncovered();
	if (changed) SayDeletion(context);
	if (Targets().empty()) {
		if (g_place.widget) {
			g_place = {};
			NativeUi::ClearCursor();
			PlaceSpeech::Shared().Forget();
			// Nor is the place left named late, over the voice of the dialogue that covered it.
			CursorVoice::Forget();
		}
		return;
	}
	// The belt counts from the bottom row. When rows come or go above it the
	// cursor stays on its slot, and the pointer follows the slot to where it is drawn now.
	bool redrawn = false;
	int rows = 0;
	for (size_t i = 0; i < Entries().size(); ++i) {
		if (!Entries()[i].belt) continue;
		rows = Targets()[i].grid.height;
		if (g_beltRows && rows != g_beltRows && g_place.widget == Entries()[i].widget) {
			g_place.anchor.y += rows - g_beltRows;
			g_place.travel.y += rows - g_beltRows;
			redrawn = true;
		}
	}
	// The things are listed again when their number changes under the same
	// panels: 2026-09-30 the NPC's two answers appeared over the hire list, the
	// menu's name stayed the same, and the log could not show they were there.
	const bool recount = Targets().size() != g_things && now - g_thingsLogged >= 1000;
	const auto client = MenuMouse::ClientSize();
	const bool resized = client.x > 0 && (client.x != g_client.x || client.y != g_client.y);
	if (changed || rows != g_beltRows || recount || resized) {
		MenuModel::Census(context, menu);
		g_things = Targets().size();
		g_thingsLogged = now;
		g_client = client;
	}
	g_beltRows = rows;
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	auto place = MenuCursor::Settle(Targets(), back, holding);
	if (!place.widget && !(changed && g_entered)) place = MenuCursor::Settle(Targets(), g_place, holding);
	// The last point spent takes every "+" with it: the cursor stays on that attribute's row.
	if (!place.widget && !changed && g_statButton) place = MenuCursor::OnRow(Targets(), *g_statButton);
	const bool arriving = g_arrival.Feed(now, menu, g_moved);
	bool rebuilt = false; // the same control in a new widget: not a step
	if (!place.widget) rebuilt = (place = MovedTo()).widget != 0;
	// A character deleted or added: a cursor on the list goes to the row the game chose.
	if (const auto chosen = MenuOrderService::Chosen(); recounted && chosen.widget && NativeListRows::Of(place.widget)) place = chosen;
	const bool entering = !place.widget;
	if (entering) {
		if (!MenuCursor::Find(Targets(), g_place.widget)) { g_place = {}; NativeUi::ClearCursor(); }
		place = Entrance();
	}
	if (arriving && entering) { g_refreshAt = now + MenuArrival::LookMs; return; }
	if (place == g_place && holding == g_holding && !redrawn) return;
	// What the menu is called is heard out first, unless an arrow asks sooner.
	if (now < g_titleUntil) { g_refreshAt = g_titleUntil; return; }
	g_entered = entering;
	if (entering && changed) g_moved = false;
	// The game's focus can be there first as a menu opens, as what covered it closes, and where an item was laid down,
	// and its reader has named the place already: the Chronicle's button and the character under the exit question
	// were said twice.
	const bool returned = back.widget && place.widget == back.widget;
	const bool stayed = !returned && !entering && place == g_place;
	const auto* entry = EntryOf(place.widget);
	bool named = false;
	if (entry && (returned || entering || rebuilt || stayed)) {
		const auto* target = MenuCursor::Find(Targets(), place.widget);
		const PlaceSpeech::Place there{0, place.widget, entry->cells ? Selection(*entry, place.anchor, target ? target->grid.height : 1) : 0};
		const auto& book = PlaceSpeech::Shared();
		// Where the cursor stayed, what the place holds may have changed. The readout calls an item by its tooltip's
		// name, "Magic, Sturdy Buckler", where the cursor knows only "Buckler".
		named = stayed ? book.Named(there, Name(*entry, place))
			|| book.Named(there, ItemHandReader::RecallName(NativeGroundItems::ItemUnitLabel(MenuModel::ItemAt(*entry, place)))) : book.Named(there);
	}
	// The readers say a place once. One come back to, or where an item was taken or put, is said
	// again, with the value a dropdown left or the slot as it stands now.
	if (!named && (place == g_place || returned)) FocusTracker::Reannounce();
	(void)Land(context, now, place, named);
	if (named) CursorVoice::Settled();
}

// The wheel, turned over the list until the row is in view: one notch to see how far a notch
// goes, then as many as the rest takes. Not every list goes as far as its rows are apart.
void Scrolled(const D2RL::PluginContext* context, uint64_t now) {
	if (g_edge.on) return;
	auto& scroll = g_scrolling;
	if (!scroll.place.widget || MenuMouse::Busy()) return;
	Refresh(context, now);
	if (!scroll.place.widget) return; // the look brought it in and landed
	const auto* row = MenuCursor::Find(Targets(), scroll.place.widget);
	if (!row) { scroll = {}; return; }
	const int beyond = MenuCursor::Beyond(*row);
	if (!beyond) { const Place place = scroll.place; (void)Land(context, now, place); return; }
	const int moved = std::abs(scroll.beyond - beyond);
	if (scroll.notches && !moved && ++scroll.stuck >= ScrollStuck) {
		AsyncLog::WarnF(context, "[cursor] scroll: %s stays %d pixels out of view", EntryOf(row->widget)->name.c_str(), beyond);
		ScreenReader::Speak(Strings::Current().unavailable, true);
		scroll = {};
		return;
	}
	const int perNotch = scroll.notches && moved ? std::max(1, moved / std::abs(scroll.notches)) : 0;
	const int notches = perNotch ? std::clamp((std::abs(beyond) + perNotch - 1) / perNotch, 1, MaxNotches) : 1;
	scroll.beyond = beyond;
	scroll.notches = beyond > 0 ? -notches : notches;
	const auto& frame = row->frame;
	AsyncLog::InfoF(context, "[cursor] scroll: %s lies %d pixels out of view; %d notches", EntryOf(row->widget)->name.c_str(), beyond, scroll.notches);
	MenuMouse::WheelAt({frame.x, frame.y, frame.width, frame.height}, scroll.notches);
}

// The notch at the edge of such a list has turned. Rows that changed are stepped on, by the same
// step made again; rows that did not mean the list ended, and the step goes where it was going.
void EdgeTurned(const D2RL::PluginContext* context, uint64_t now) {
	if (!g_edge.on || MenuMouse::Busy()) return;
	const Edge edge = g_edge;
	g_edge = {};
	Refresh(context, now);
	if (RowWords(edge.group) == edge.rows) {
		MenuArrowLog::Step(context, edge.direction, g_place, edge.beyond, "the list ended");
		if (edge.beyond == g_place) SayAgain(context, now);
		else (void)Land(context, now, edge.beyond);
		return;
	}
	const auto next = MenuCursor::Move(Targets(), g_place, edge.direction, false, Links());
	const auto* to = MenuCursor::Find(Targets(), next.widget);
	if (to && to->group == edge.group && next != g_place) {
		MenuArrowLog::Step(context, edge.direction, g_place, next, "a row the list brought in");
		(void)Land(context, now, next);
	} else {
		MenuArrowLog::Step(context, edge.direction, g_place, g_place, "the list's rows changed under the cursor");
		// The rows stood still and their words moved: the same place says the next one.
		if (const auto* entry = EntryOf(g_place.widget)) { PlaceSpeech::Shared().Again(Here()); CursorVoice::Say(Here(), Name(*entry, g_place)); }
	}
}

void Step(const D2RL::PluginContext* context, uint64_t now, Direction direction, bool held) {
	if (!g_engaged) {
		g_engaged = true;
		(void)g_arrival.End();
		PlaceSpeech::Shared().Forget(); // a key asks where it is, whatever was said before
		Refresh(context, now);
		g_moved = true;
		g_entered = false;
		MenuArrowLog::Step(context, direction, {}, g_place, "the first press takes the cursor");
		return; // the first press says where the cursor is
	}
	g_entered = false;
	const bool waited = (g_arrival.End() || now < g_titleUntil) && !g_place.widget;
	g_titleUntil = 0;
	g_logBuild = true;
	if (waited) PlaceSpeech::Shared().Forget();
	Refresh(context, now);
	g_moved = true;
	g_entered = false;
	if (waited) { // the press ends the wait, and says where the cursor is
		MenuArrowLog::Step(context, direction, {}, g_place, "the press ends the wait");
		return;
	}
	if (!g_place.widget) {
		MenuArrowLog::Step(context, direction, {}, {}, "there is no control to step from");
		return;
	}
	if (direction == Direction::Left || direction == Direction::Right)
		if (const auto* entry = EntryOf(g_place.widget); entry && MenuControls::Adjust(context, now, *entry, direction == Direction::Right)) {
			MenuArrowLog::Step(context, direction, g_place, g_place, "changes the value");
			return;
		}
	if (MenuOrderService::Holds()) {
		using Key = MenuOrder::Key;
		Ordered(context, now, direction == Direction::Up ? Key::Up : direction == Direction::Down ? Key::Down
			: direction == Direction::Left ? Key::Left : Key::Right, held);
		return;
	}
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	const Place from = g_place;
	auto links = Links();
	Place back;
	if (!g_arrowReturn.load()) g_path.clear();
	else if (!g_path.empty() && g_path.back().direction == direction && (back = MenuCursor::Settle(Targets(), g_path.back().to, holding)).widget)
		links.push_back({g_path.back().from, back, direction});
	MenuCursor::Reason reason{};
	auto next = MenuCursor::Move(Targets(), g_place, direction, holding, links, &reason);
	const char* why = back.widget && next == back ? "retraces the last step" : MenuCursor::Describe(reason);
	// A bar of tabs is come to on the open tab, wherever the step came from.
	if (const auto* bar = next.widget != g_place.widget ? EntryOf(next.widget) : nullptr; bar && bar->kind == Kind::Tabs && bar->cells)
		if (const int open = NativeUi::SelectedTab(bar->widget); open >= 0) next = {bar->widget, {open, 0}, {open, 0}};
	// Past the edge of a list that keeps only the rows in view, more may come.
	const auto* row = MenuCursor::Find(Targets(), g_place.widget);
	const auto* to = MenuCursor::Find(Targets(), next.widget);
	const bool upright = direction == Direction::Up || direction == Direction::Down;
	if (row && upright && row->group && (next == g_place || !to || to->group != row->group) && Recycles(*row)) {
		g_edge = {true, direction, next, row->group, RowWords(row->group)};
		MenuArrowLog::Step(context, direction, g_place, g_place, "past the edge of its list, which scrolls first");
		const auto& frame = row->frame;
		AsyncLog::InfoF(context, "[cursor] scroll: past the edge of the list, one notch %s", direction == Direction::Up ? "up" : "down");
		MenuMouse::WheelAt({frame.x, frame.y, frame.width, frame.height}, direction == Direction::Up ? 1 : -1);
		return;
	}
	MenuArrowLog::Step(context, direction, g_place, next, next == g_place ? MenuCursor::Describe(MenuCursor::Reason::Nowhere) : why);
	if (next == g_place) {
		// Nothing that way: where the cursor is, again.
		SayAgain(context, now);
		return;
	}
	if (!Land(context, now, next) || g_place != next || !g_arrowReturn.load()) return;
	if (back.widget && next == back) {
		g_path.pop_back();
	} else {
		if (g_path.size() >= MaxPath) g_path.erase(g_path.begin());
		g_path.push_back({next, from, MenuCursor::Opposite(direction)});
	}
}

void StepList(const D2RL::PluginContext* context, uint64_t now, int delta) {
	if (!g_engaged) {
		g_engaged = true;
		AsyncLog::Info(context, "[cursor] taken by Tab");
		Refresh(context, now);
	}
	(void)g_arrival.End();
	g_titleUntil = 0;
	g_logBuild = true;
	Refresh(context, now);
	g_moved = true;
	g_entered = false;
	g_path.clear();
	if (MenuOrderService::Holds()) {
		Ordered(context, now, delta > 0 ? MenuOrder::Key::NextList : MenuOrder::Key::PreviousList, false);
		return;
	}
	const auto next = MenuCursor::ListStep(Targets(), g_place, delta);
	AsyncLog::InfoF(context, "[cursor] %s on the list: %zu listed", delta > 0 ? "next" : "previous", MenuCursor::List(Targets()).size());
	if (!next.widget || next == g_place) {
		SayAgain(context, now);
		return;
	}
	(void)Land(context, now, next);
}

void NoteDeletion() {
	for (const auto& entry : Entries())
		if (const auto places = NativeListRows::Of(entry.widget); places && places->chosen == places->row) { g_deleting = Name(entry, {}); return; }
}

void SayTab(uint64_t now, const std::string& name, bool onTab, bool readerSays) {
	g_moved = true;
	CursorVoice::SetSaid(onTab ? name : std::string{});
	g_titleUntil = now + TitleMs;
	if (readerSays) {
		CursorVoice::ExpectTab(now, name);
		return;
	}
	ScreenReader::Speak(name, true);
	PlaceSpeech::Shared().Tab(name, now);
	CursorVoice::Settled();
}

bool Jump(const D2RL::PluginContext* context, uint64_t now, bool last) {
	if (!MenuOrderService::Holds() || !g_engaged) return false;
	Refresh(context, now);
	if (!g_place.widget) return false;
	g_moved = true;
	g_entered = false;
	Ordered(context, now, last ? MenuOrder::Key::Last : MenuOrder::Key::First, false);
	return true;
}

void SayAgain(const D2RL::PluginContext* context, uint64_t now) {
	// Where you are, with the place in the list.
	if (const std::string at = g_engaged ? MenuOrderService::Position(g_place) : std::string{}; !at.empty()) {
		const std::string words = Words() + ", " + at;
		AsyncLog::InfoF(context, "[cursor] where: \"%s\"", words.c_str());
		CursorVoice::Settled();
		ScreenReader::Speak(words, true);
		return;
	}
	Repeat(context, now);
}

void NameAgain(uint64_t now) {
	const auto* entry = g_engaged ? EntryOf(g_place.widget) : nullptr;
	if (!entry) return;
	CursorVoice::SetSaid({});
	PlaceSpeech::Shared().Again(Here());
	CursorVoice::Expect(now, Name(*entry, g_place));
}

void NameIfSilent(const D2RL::PluginContext* context, uint64_t now) { CursorVoice::Tick(context, now, Here()); }

void BeginTick() { g_tickStart = Clock::now(); }
bool Engaged() { return g_engaged; }
void Engage() { g_engaged = true; }
const Place& At() { return g_place; }
const std::string& Menu() { return g_menu; }
bool Moved() { return g_moved; }
bool Landed() { return g_landed; }
bool Holding() { return g_holding; }
bool Turning() { return MenuMouse::Busy() || g_scrolling.place.widget || g_edge.on; }
bool ParkOwed() { return g_parkOwed; }
void RefreshAt(uint64_t when) { g_refreshAt = when; }
void ForgetPath() { g_path.clear(); }
void Follow(const Place& place) { g_place = place; }
void Leave() { g_place = {}; NativeUi::ClearCursor(); }
void NoteRowClick(uintptr_t widget, uint64_t now) { g_rowClicked = widget ? RowClick{widget, now} : RowClick{}; }
bool RowJustClicked(uintptr_t widget, uint64_t now) { return g_rowClicked.widget == widget && now - g_rowClicked.at < RowPairMs; }
bool ArrowReturn() { return g_arrowReturn.load(); }
void SetArrowReturn(bool on) { g_arrowReturn = on; }

void RefreshIfDue(const D2RL::PluginContext* context, uint64_t now) {
	if (g_engaged && now >= g_refreshAt && !MenuMouse::Busy()) Refresh(context, now);
}

void Reset() {
	Release(nullptr, "reset");
	g_beltRows = 0;
	g_deleting.clear();
}
}
