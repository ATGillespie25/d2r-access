#include "menu_cursor_service.h"

#include "async_log.h"
#include "click_words.h"
#include "cursor_voice.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "gold_moved.h"
#include "hire_stats.h"
#include "inventory_arrival_service.h"
#include "inventory_cursor.h"
#include "item_hand_reader.h"
#include "menu_actions.h"
#include "menu_arrow_log.h"
#include "menu_answer.h"
#include "menu_arrival.h"
#include "menu_controls.h"
#include "menu_landing.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "menu_nearest.h"
#include "menu_parts.h"
#include "menu_scroll.h"
#include "modal_reader.h"
#include "native_class_choice.h"
#include "native_ground_items.h"
#include "native_list_rows.h"
#include "native_memory.h"
#include "native_tooltips.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "place_here.h"
#include "place_words.h"
#include "quest_pane.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "skill_list_hand.h"
#include "sort_report.h"
#include "speech_strings.h"

#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <vector>

namespace D2RAccess::MenuCursorService {
namespace {
using GridJump::Direction;
using MenuCursor::Place;
using MenuModel::Clock;
using MenuModel::DropdownList;
using MenuModel::Entries;
using MenuModel::Entry;
using MenuModel::EntryOf;
using MenuModel::Ms;
using MenuModel::Name;
using MenuModel::PointerRect;
using MenuModel::Selection;
using MenuModel::Targets;

// Policy, not game constants.
constexpr uint64_t RefreshMs = 250;     // how often the open menu is looked at again
constexpr uint64_t TurnMs = 1000;       // guess: a tab clicked for the cursor that is not open by then does not open
constexpr uint64_t RefreshShare = 6;    // a long menu is looked at again less often: never more than a sixth of the time

constexpr std::string_view DeletePanel = "DeleteCharacterModal";

// Where the cursor stood when a panel covered it, to go back to when that panel closes.
struct Covered { std::string by; Place place; bool moved = false; };
std::vector<Covered> g_covered;
std::string g_deleting;     // the character the delete button was pressed for, until its modal opens
std::string g_menu;         // the open panels by name, to tell one menu from the next
Place g_place;
bool g_engaged = false;     // the cursor is the keyboard's; false while a pad has the menu
bool g_holding = false;     // an item was in hand when the pointer was last placed
bool g_landed = false;      // the pointer went to where the cursor is
uint64_t g_refreshAt = 0;
MenuAnswer::Lookout g_lookout; // for what the last click changes
bool g_heldOff = false;
size_t g_things = 0;        // how many things the menu had when they were last listed in the log
uint64_t g_thingsLogged = 0;
NativeUi::Cell g_client{0, 0}; // client size last logged in Census
bool g_parkOwed = false;    // the cursor put the pointer somewhere, and play has not parked it yet
bool g_entered = false;     // the cursor is where the menu was entered, and no key has moved it
bool g_moved = false;       // see Moved: a tab turned enters its page anew, and is a key all the same
MenuArrival::Wait g_arrival; // the main menu is still coming in, and the cursor waits for the character list
std::string g_name, g_panel; // the control the cursor is on and its panel, by name
bool g_titled = false;      // the cursor waits to land: what the menu is called is said first (Titled)
uint64_t g_turnUntil = 0;   // a tab was clicked for the cursor, and is waited for until then

Clock::time_point g_tickStart;     // when this tick of the menu began
bool g_logBuild = false;           // the next build is a key's, and is logged whatever it costs
uint64_t g_buildLogged = 0;        // when a build was last logged for being slow
constexpr double SlowBuildMs = 10; // a build this slow is logged, at most once a second

// Whether what the menu is called is still to be said, by its reader or by the cursor's own voice, or being said.
bool Titled() {
	return g_titled = g_titled && (CursorVoice::ExpectsTab() || !ScreenReader::Quiet());
}

PlaceSpeech::Place Here() { return PlaceSpeech::PlaceOf({0, g_place.widget}); }

struct Landing {
	bool named = false;   // a reader has named the place already
	bool unasked = false; // no key brought the cursor here, so its words wait
	bool lifted = false;  // the item was taken from here: "In hand" is said, and what the place is now goes without saying
};
bool Land(const D2RL::PluginContext* context, uint64_t now, const Place& place, Landing how = {}) {
	const auto* entry = EntryOf(place.widget);
	if (!entry) return false;
	// A row out of view is scrolled in first; the pointer goes to it once it is there.
	if (const auto* row = MenuCursor::Find(Targets(), place.widget); row && MenuCursor::Beyond(*row) != 0) {
		MenuScroll::Bring(place);
		return true;
	}
	MenuScroll::Forget();
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	const auto rect = PointerRect(*entry, place, holding);
	if (!rect) {
		AsyncLog::WarnF(context, "[cursor] no rectangle for %s (%s); the cursor stays", entry->name.c_str(), entry->type.c_str());
		return false;
	}
	// A question about another place is not one about this.
	if (place.widget != g_place.widget) MenuParts::Unask();
	g_place = place;
	g_name = entry->name;
	g_panel = NativeWidgets::ReadName(entry->panel);
	g_holding = holding;
	CursorVoice::SetSaid({});
	g_landed = MenuLanding::Point(context, now, *entry, place, *rect, holding, Ms(g_tickStart, Clock::now()));
	if (g_landed) g_parkOwed = true; // the pointer is the cursor's until play takes it off the world
	PlaceSpeech::Shared().Landed(Here(), how.named);
	MenuNearest::Landed(place);
	if (how.lifted) {
		PlaceSpeech::Shared().Own(Here());
		CursorVoice::Settled();
		return true;
	}
	const std::string heading = MenuParts::Stand(place), line = MenuParts::Line(place);
	// The list the cursor came into is named with its place, in one line.
	if (!heading.empty()) PlaceSpeech::Shared().Owe(heading);
	// No reader names a class or a row of an open dropdown (MEASURED 2026-09-27):
	// waiting for one only left them silent, so they are named at once. Nor a
	// skill icon or a gold line of the hire list: left to the wait they were
	// called "Skill2" and "YourGoldTooltipWidget" (MEASURED 2026-09-30).
	if (!line.empty() || NativeClassChoice::IsFigure(entry->widget) || g_menu.starts_with(DropdownList)
		|| !HireStats::Said(entry->widget, entry->panel).empty()) {
		const std::string name = line.empty() ? PlaceWords::Called(*entry, place) : line;
		AsyncLog::InfoF(context, "[cursor] said at once \"%s\"", name.c_str());
		CursorVoice::Say(Here(), name, !how.unasked);
		// A part's words stand for the place: the readers would name the item under a held one over them.
		if (!line.empty()) PlaceSpeech::Shared().Own(Here());
		CursorVoice::Settled();
	} else CursorVoice::Expect();
	MenuLanding::Choose(context, now, *entry, *rect, g_landed);
	return true;
}

// The way to a list behind a tab: the tab is clicked, and the cursor goes there once it is open.
void Turn(const D2RL::PluginContext* context, uint64_t now, const Place& tab) {
	const auto* entry = EntryOf(tab.widget);
	if (!entry) { MenuParts::GiveUp(); return; }
	g_turnUntil = now + TurnMs;
	MenuActions::ClickWidget(context, now, tab.widget, entry->cells ? Selection(*entry, tab.anchor, 1) : NativeUi::FocusSelection(tab.widget), "the tab of a list");
}

std::string Words() { const auto* entry = EntryOf(g_place.widget); return entry ? PlaceWords::Again(*entry, g_place) : std::string{}; }

void Repeat(const D2RL::PluginContext* context) {
	if (MenuParts::Holds() && g_engaged && g_place.widget) {
		// The quest is being opened: the answer is on its way, and before it the pane is another's.
		if (QuestPane::Shared().Owes() && CursorVoice::Expects()) return;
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
	if (g_engaged && EntryOf(g_place.widget)) CursorVoice::Expect();
}

// A key in a menu of a set order, from where the cursor is.
void Ordered(const D2RL::PluginContext* context, uint64_t now, MenuOrder::Key key, bool held) {
	const auto result = MenuParts::Press(context, g_place, key, held);
	if (result.outcome == MenuOrder::Outcome::Moved) (void)Land(context, now, result.to);
	else if (result.outcome == MenuOrder::Outcome::Turn) Turn(context, now, result.to);
	else if (result.outcome != MenuOrder::Outcome::Silent) Repeat(context);
}

// A panel that took the menu over is noted with where the cursor stood, and when it is gone
// that place is given back.
Place Uncovered() {
	const auto& open = PanelState::OpenPanels();
	const std::string& cover = MenuModel::Cover();
	if (!cover.empty() && std::none_of(g_covered.begin(), g_covered.end(), [&cover](const Covered& covered) { return covered.by == cover; }))
		g_covered.push_back({cover, g_place, g_moved});
	Place place;
	// The panel in front of the multiplayer window is none of the game's, and open while it is the cover.
	while (!g_covered.empty() && g_covered.back().by != cover && std::find(open.begin(), open.end(), g_covered.back().by) == open.end()) {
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

}

void Release(const D2RL::PluginContext* context, const char* reason) {
	if (g_engaged && context) AsyncLog::InfoF(context, "[cursor] released: %s", reason);
	g_engaged = false;
	ClickWords::SetKeyboard(false);
	ModalReader::SetKeyMenu(false);
	g_landed = false;
	g_place = {};
	MenuNearest::Forget();
	MenuScroll::Forget();
	g_covered.clear();
	MenuParts::Forget();
	SortReport::Forget();
	g_entered = g_moved = false;
	g_menu.clear();
	g_client = {0, 0};
	CursorVoice::Forget();
	QuestPane::Shared().Reset();
	if (NativeTooltips::Elsewhere()) NativeTooltips::Landed();
	g_titled = false;
	g_turnUntil = 0;
	g_arrival = {};
	SkillListHand::Reset();
	MenuControls::Forget();
	PlaceSpeech::Shared().Forget();
	MenuLanding::NoteRowClick(0, 0);
	g_lookout.End();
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

void Refresh(const D2RL::PluginContext* context, uint64_t now, bool key) {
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
	MenuParts::Read(context);
	SortReport::Tick(context, now);
	SkillListHand::Watch(context, menu);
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
	const auto belt = MenuNearest::FollowBelt(g_place);
	// The things are listed again when their number changes under the same
	// panels: 2026-09-30 the NPC's two answers appeared over the hire list, the
	// menu's name stayed the same, and the log could not show they were there.
	const bool recount = Targets().size() != g_things && now - g_thingsLogged >= 1000;
	const auto client = MenuMouse::ClientSize();
	const bool resized = client.x > 0 && (client.x != g_client.x || client.y != g_client.y);
	if (changed || belt.changed || recount || resized) {
		MenuModel::Census(context, menu, !MenuParts::Holds());
		MenuParts::Census(context);
		g_things = Targets().size();
		g_thingsLogged = now;
		g_client = client;
	}
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	// A place nobody has moved from is no reason to stay: with other panels open, or itself gone, the menu is entered.
	const bool afresh = g_entered && (changed || !MenuCursor::Find(Targets(), g_place.widget));
	const Place stays = afresh ? Place{} : g_place;
	const auto settled = MenuParts::Holds() ? MenuParts::Settle(back, stays)
		: MenuParts::Settled{MenuNearest::Settle(back, stays, holding, changed)};
	Place place = settled.place;
	const bool arriving = g_arrival.Feed(menu, MenuArrival::Loads(PanelState::OpenPanels()), g_moved && MenuArrival::InShell(g_panel));
	bool rebuilt = settled.same && place.widget != g_place.widget; // the same control in a new widget: not a step
	if (!place.widget) rebuilt = (place = MovedTo()).widget != 0;
	if (g_turnUntil && !MenuParts::Turning()) g_turnUntil = 0;
	if (g_turnUntil && now >= g_turnUntil) {
		g_turnUntil = 0;
		MenuParts::GiveUp();
		AsyncLog::Warn(context, "[cursor] the tab that was clicked did not open");
		ScreenReader::Speak(Strings::Current().unavailable, true);
	}
	const bool entering = !place.widget;
	if (entering) {
		if (!MenuCursor::Find(Targets(), g_place.widget)) { g_place = {}; NativeUi::ClearCursor(); }
		if (arriving) { g_refreshAt = now + MenuArrival::LookMs; return; }
		if (MenuParts::Turning()) return;
		place = MenuNearest::Entrance();
		if (MenuParts::Holds()) {
			const auto entrance = MenuParts::Entrance(place);
			if (entrance.outcome == MenuOrder::Outcome::Turn) { Turn(context, now, entrance.to); return; }
			place = entrance.to;
		}
	}
	if (place == g_place && holding == g_holding && !belt.moved) {
		// The click on the bar of menus opened nothing else: the pointer comes back, and nothing is news.
		if (const auto* on = NativeTooltips::Elsewhere() ? EntryOf(place.widget) : nullptr)
			if (const auto rect = PointerRect(*on, place, holding)) g_landed = MenuLanding::Point(context, now, *on, place, *rect, holding, 0);
		return;
	}
	// What the menu is called is heard out first, unless an arrow asks sooner.
	if (Titled()) return;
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
		named = stayed ? book.IsSpokenFor(there) || book.Named(there, Name(*entry, place))
			|| book.Named(there, ItemHandReader::RecallName(NativeGroundItems::ItemUnitLabel(MenuModel::ItemAt(*entry, place)))) : book.Named(there);
	}
	// The readers say a place once. One come back to, or where an item was taken or put, is said
	// again, with the value a dropdown left or the slot as it stands now.
	if (!named && (place == g_place || returned)) FocusTracker::Reannounce();
	// A question has its first answer behind it: the words come first, whatever key was pressed while they were read.
	const bool answer = entering && !key && entry && PanelReaders::Question(NativeWidgets::ReadName(entry->panel));
	(void)Land(context, now, place, {.named = named, .unasked = !entering || answer, .lifted = stayed && !g_holding && holding && ItemHandReader::HandSpeech()});
	if (answer || (!entering && !returned)) PlaceSpeech::Shared().ByItself();
	if (named) CursorVoice::Settled();
}

void Scrolled(const D2RL::PluginContext* context, uint64_t now) {
	if (MenuNearest::AtEdge() || !MenuScroll::Row().widget || MenuMouse::Busy()) return;
	Refresh(context, now);
	if (!MenuScroll::Row().widget) return; // the look brought it in and landed
	if (MenuScroll::Turned(context, now, g_place)) { const Place row = MenuScroll::Row(); (void)Land(context, now, row); }
}

void EdgeTurned(const D2RL::PluginContext* context, uint64_t now) {
	if (!MenuNearest::AtEdge() || MenuMouse::Busy()) return;
	Refresh(context, now);
	if (!MenuNearest::Turned(now)) return;
	const auto edge = MenuNearest::Edged(context, g_place);
	if (edge.renamed) {
		// The rows stood still and their words moved: the same place says the next one.
		if (const auto* entry = EntryOf(g_place.widget)) { PlaceSpeech::Shared().Again(Here()); CursorVoice::Say(Here(), Name(*entry, g_place)); }
	} else if (edge.step.outcome == MenuNearest::Outcome::Moves) (void)Land(context, now, edge.step.to);
	else SayAgain(context);
}

void Step(const D2RL::PluginContext* context, uint64_t now, Direction direction, bool held) {
	if (!g_engaged) {
		g_engaged = true;
		(void)g_arrival.End();
		PlaceSpeech::Shared().Forget(); // a key asks where it is, whatever was said before
		Refresh(context, now, true);
		g_moved = true;
		g_entered = false;
		MenuArrowLog::Step(context, direction, {}, g_place, "the first press takes the cursor");
		return; // the first press says where the cursor is
	}
	g_entered = false;
	const bool titled = Titled(), waited = (g_arrival.End() || titled) && !g_place.widget;
	g_titled = false;
	g_logBuild = true;
	if (waited) PlaceSpeech::Shared().Forget();
	Refresh(context, now, true);
	g_moved = true;
	g_entered = false;
	if (waited) { // the press ends the wait, and says where the cursor is
		MenuArrowLog::Step(context, direction, {}, g_place, "the press ends the wait");
		return;
	}
	if (!g_place.widget) {
		MenuArrowLog::Step(context, direction, {}, {}, "there is no control to step from");
		// A townsperson's words have the screen to themselves: an arrow reads them again, as backslash does.
		if (!held) MenuActions::SayAgain(context);
		return;
	}
	if (direction == Direction::Left || direction == Direction::Right)
		if (const auto* entry = EntryOf(g_place.widget); entry && MenuControls::Adjust(context, now, *entry, direction == Direction::Right)) {
			MenuArrowLog::Step(context, direction, g_place, g_place, "changes the value");
			return;
		}
	if ((direction == Direction::Left || direction == Direction::Right) && MenuParts::Step(g_place, direction == Direction::Right, {.context = context, .now = now})) {
		MenuArrowLog::Step(context, direction, g_place, g_place, "changes the part's value");
		return;
	}
	if (MenuParts::Holds()) {
		using Key = MenuOrder::Key;
		Ordered(context, now, direction == Direction::Up ? Key::Up : direction == Direction::Down ? Key::Down
			: direction == Direction::Left ? Key::Left : Key::Right, held);
		return;
	}
	const bool holding = InventoryCursor::HoldingItem(context).value_or(false);
	const auto step = MenuNearest::Arrow(context, now, g_place, direction, holding);
	if (step.outcome == MenuNearest::Outcome::Stays) SayAgain(context); // nothing that way: where the cursor is, again
	else if (step.outcome == MenuNearest::Outcome::Moves && Land(context, now, step.to) && g_place == step.to) MenuNearest::Stepped();
}

void StepList(const D2RL::PluginContext* context, uint64_t now, int delta) {
	if (!g_engaged) {
		g_engaged = true;
		AsyncLog::Info(context, "[cursor] taken by Tab");
		Refresh(context, now, true);
	}
	(void)g_arrival.End();
	g_titled = false;
	g_logBuild = true;
	Refresh(context, now, true);
	g_moved = true;
	g_entered = false;
	MenuNearest::ForgetPath();
	if (MenuParts::Holds()) {
		Ordered(context, now, delta > 0 ? MenuOrder::Key::NextList : MenuOrder::Key::PreviousList, false);
		return;
	}
	const auto step = MenuNearest::List(context, g_place, delta);
	if (step.outcome == MenuNearest::Outcome::Moves) (void)Land(context, now, step.to);
	else MenuActions::SayAgain(context);
}

void NoteDeletion() {
	for (const auto& entry : Entries())
		if (const auto places = NativeListRows::Of(entry.widget); places && places->chosen == places->row) { g_deleting = Name(entry, {}); return; }
}

void SayTab(const std::string& name, bool onTab, bool readerSays) {
	g_moved = true;
	CursorVoice::SetSaid(onTab ? name : std::string{});
	g_titled = true;
	if (readerSays) {
		CursorVoice::ExpectTab(name);
		return;
	}
	ScreenReader::Speak(name, true);
	PlaceSpeech::Shared().Tab(name);
	CursorVoice::Settled();
}

bool Jump(const D2RL::PluginContext* context, uint64_t now, bool last) {
	if (!MenuParts::Holds() || !g_engaged) return false;
	Refresh(context, now);
	if (!g_place.widget) return false;
	g_moved = true;
	g_entered = false;
	Ordered(context, now, last ? MenuOrder::Key::Last : MenuOrder::Key::First, false);
	return true;
}

bool TurnTab(const D2RL::PluginContext* context, uint64_t now, int delta) {
	if (!MenuParts::Holds() || !g_engaged) return false;
	g_titled = false;
	g_logBuild = true;
	Refresh(context, now);
	const auto turn = g_place.widget ? MenuParts::TurnTab(g_place, delta) : std::nullopt;
	if (!turn) return false;
	g_moved = true;
	g_entered = false;
	if (turn->outcome == MenuOrder::Outcome::Turn) Turn(context, now, turn->to);
	else if (turn->outcome == MenuOrder::Outcome::Moved) (void)Land(context, now, turn->to);
	else Repeat(context);
	return true;
}

void Usable(const D2RL::PluginContext* context, uint64_t now, bool back) {
	const auto& strings = Strings::Current();
	g_engaged = true;
	g_titled = false;
	g_logBuild = true;
	Refresh(context, now);
	g_moved = true;
	g_entered = false;
	using Kind = MenuLayer::Usable::Kind;
	const auto usable = MenuParts::Holds() && g_place.widget ? MenuParts::Next(g_place, back) : MenuParts::Usable{};
	AsyncLog::InfoF(context, "[cursor] next usable place%s: %d \"%s\"", back ? ", back" : "", static_cast<int>(usable.kind), usable.say.c_str());
	switch (usable.kind) {
	case Kind::Moved:       (void)Land(context, now, usable.to); break;
	case Kind::Turn:        Turn(context, now, usable.to); break;
	case Kind::Stays:       Repeat(context); break;
	case Kind::Say:         ScreenReader::Speak(usable.say, true); break;
	case Kind::NoRoom:      ScreenReader::Speak(strings.noRoom, true); break;
	case Kind::Unavailable: ScreenReader::Speak(strings.unavailable, true); break;
	}
}

void SayAgain(const D2RL::PluginContext* context) {
	// Where you are, with the place in the list.
	if (const std::string at = g_engaged ? MenuParts::Where(g_place) : std::string{}; !at.empty()) {
		std::string words = Words() + ", " + at;
		// Over a question the buttons alone do not say what they answer, so it comes first.
		if (std::string asked = QuestionReader::Text(MenuModel::Dialog()); !asked.empty()) {
			const bool ended = std::string_view(".?!").find(asked.back()) != std::string_view::npos;
			words = asked + (ended ? " " : ". ") + words;
		}
		AsyncLog::InfoF(context, "[cursor] where: \"%s\"", words.c_str());
		CursorVoice::Settled();
		ScreenReader::Speak(words, true);
		return;
	}
	Repeat(context);
}

void NameAgain() {
	if (!g_engaged || !EntryOf(g_place.widget)) return;
	CursorVoice::SetSaid({});
	PlaceSpeech::Shared().Again(Here());
	CursorVoice::Expect();
}

void NameIfSilent(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	// The answer to a key on an item comes before the name of what the cursor is on.
	if (InventoryArrivalService::Owes() || GoldMoved::Owes()) CursorVoice::Hold();
	QuestPane::Shared().Update(MenuMouse::Busy());
	CursorVoice::Tick(context, now, Here(), [] {
		const auto* entry = EntryOf(g_place.widget);
		return entry ? PlaceWords::Called(*entry, g_place) : std::string{};
	});
	if (const std::string rest = g_engaged ? MenuParts::Follow(g_place, now) : std::string{}; !rest.empty()) {
		AsyncLog::InfoF(context, "[cursor] the rest of the question: \"%s\"", rest.c_str());
		ScreenReader::Speak(rest, false);
	}
}

void BeginTick(uint64_t now) {
	g_tickStart = Clock::now();
	const auto& panel = g_lookout.Panel();
	g_lookout.Tick(MenuMouse::Busy(), !panel.empty() && std::ranges::any_of(PanelState::OpenPanels(), [&panel](const auto& open) { return open.starts_with(panel); }), now);
	// A click of play that opened nothing: no cursor will land, and the pointer is the player's again.
	if (!g_engaged && !g_lookout.On() && NativeTooltips::Elsewhere()) NativeTooltips::Landed();
}
bool Engaged() { return g_engaged; }
void Engage() { g_engaged = true; }
const Place& At() { return g_place; }
const std::string& Menu() { return g_menu; }
bool Moved() { return g_moved; }
bool Landed() { return g_landed; }
bool Holding() { return g_holding; }
bool Turning() { return MenuMouse::Busy() || MenuScroll::Row().widget || MenuNearest::AtEdge() || MenuParts::Turning(); }
bool ParkOwed() { return g_parkOwed; }
void RefreshAt(uint64_t when) { g_refreshAt = when; }
void HoldOff() { g_heldOff = true; g_refreshAt = 0; }
void LookOut(uint64_t now, std::string_view panel) { g_lookout.Begin(now, std::string(panel)); }
void ForgetPath() { MenuNearest::ForgetPath(); }
void Follow(const Place& place) { g_place = place; (void)MenuParts::Stand(place); }
void Leave() { g_place = {}; NativeUi::ClearCursor(); }
void RefreshIfDue(const D2RL::PluginContext* context, uint64_t now) {
	const bool heard = g_titled && !Titled(); // what the menu is called: the cursor lands at once
	const bool due = !std::exchange(g_heldOff, false) && !g_lookout.Blind() && (g_lookout.On() || now >= g_refreshAt);
	if (g_engaged && (heard || due) && !MenuMouse::Busy()) Refresh(context, now);
}

void Reset() {
	Release(nullptr, "reset");
	MenuNearest::Reset();
	g_deleting.clear();
}
}
