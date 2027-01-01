#include "menu_model.h"

#include "act_tabs.h"
#include "async_log.h"
#include "character_stats.h"
#include "control_phrase.h"
#include "dialog_answer.h"
#include "hire_stats.h"
#include "inventory_place.h"
#include "list_bars.h"
#include "loader_notifications.h"
#include "localization.h"
#include "menu_mouse.h"
#include "native_belt_rows.h"
#include "menu_links.h"
#include "native_class_choice.h"
#include "native_ground_items.h"
#include "native_skill_icons.h"
#include "native_pointer.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "speech_strings.h"
#include "tab_reader.h"
#include "ui_canvas.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace D2RAccess::MenuModel {
namespace {
using GridJump::Cell;
using GridJump::Direction;
using MenuCursor::Place;
using MenuCursor::Target;
using UiText::Kind;

constexpr size_t MaxEntries = 1024;     // the options' key list runs to some 700 widgets, its bar after them
// D2RLoader's icons on the rows of the character list: nameless, and a stop between two characters (2026-11-03; the
// second marks a character of a mod, 2026-12-30).
constexpr std::string_view LoaderIcons[] = {"PluginIconTooltip", "ModIconTooltip"};
constexpr std::string_view LoaderPrefix = "D2RLoader";              // its buttons, drawn on the game's menus
constexpr std::string_view SwapPrefix = "weaponswap";               // the inventory's weapon tabs: one A from swapping
constexpr const char* WaysOut[] = {"Close", "CloseButton", "Cancel", "CancelButton"}; // in any case: the inventory's is "close"
// A list that scrolls, its bar, and a panel's mark that it takes every click: a catcher on a
// rectangle that shades the screen (SettingsPanelHD.json, PauseLayoutHD.json).
constexpr std::string_view ScrollView = "ScrollViewWidget", ListView = "ListWidget", ScrollBar = "ScrollControllerWidget";
constexpr std::string_view NotLists[] = {"DropdownListWidget", "ChatListWidget"}; // a control and a log, whatever they are called
constexpr std::string_view Shade = "RectangleWidget", Catcher = "ClickCatcherWidget";
// The list of mercenaries to hire, and the NPC's dialogue it is opened from.
constexpr std::string_view HirePanel = "HireMenuPanel", NpcDialog = DialogAnswer::Choices;

// The open menu: what each thing is, and beside it where it is for the cursor.
std::vector<Entry> g_entries;
std::vector<Target> g_targets;
// The steps made for what the arrows alone would miss, and the menu they were made for.
std::vector<MenuCursor::Link> g_links;
std::vector<Target> g_mended;
std::string g_cover;        // the panel that took the menu over at the last look, if one did
bool g_beltShown = false;   // the game's "show belt" was turned on from here, and is to be turned off
MultiplayerWindow::Front g_front;
bool g_lists = false;       // the menu has a list that scrolls, whose rows the arrows are the cursor's to walk
BuildCost g_cost;
int g_labels = 0, g_labelsPlaced = 0; // of the build being made: CharacterStats::LabelRow labels, and those PlacedRect placed

MenuCursor::Rect ToRect(const NativeUi::Rect& rect) { return {rect.x, rect.y, rect.width, rect.height}; }
NativeUi::Rect Union(const NativeUi::Rect& a, const NativeUi::Rect& b) {
	const int left = std::min(a.x, b.x), top = std::min(a.y, b.y);
	const int right = std::max(a.x + a.width, b.x + b.width), bottom = std::max(a.y + a.height, b.y + b.height);
	return {left, top, right - left, bottom - top};
}

bool WayOut(const std::string& name) {
	return std::any_of(std::begin(WaysOut), std::end(WaysOut), [&name](const char* way) { return _stricmp(name.c_str(), way) == 0; });
}
bool ListType(std::string_view type) {
	return type == ScrollView || (type.ends_with(ListView) && std::find(std::begin(NotLists), std::end(NotLists), type) == std::end(NotLists));
}

GridJump::Grid ReadGrid(uintptr_t widget) {
	GridJump::Grid grid;
	const auto start = Clock::now();
	struct Timed { Clock::time_point start; ~Timed() { g_cost.grids += Ms(start, Clock::now()); } } timed{start};
	const auto size = NativeUi::GridSize(widget);
	if (size.x < 1 || size.y < 1) return grid;
	grid.width = size.x;
	grid.height = size.y;
	std::vector<uintptr_t> units;
	for (int y = 0; y < size.y; ++y) {
		for (int x = 0; x < size.x; ++x) {
			++g_cost.cells;
			const auto slot = NativeUi::GridItemAt(widget, {x, y});
			if (!slot.known || !slot.item) continue;
			const auto known = std::find(units.begin(), units.end(), slot.item);
			if (known == units.end()) {
				// Rows are read top first and cells left first, so an item is met at its top-left cell.
				units.push_back(slot.item);
				grid.items.push_back({x, y, 1, 1});
				continue;
			}
			auto& item = grid.items[static_cast<size_t>(known - units.begin())];
			item.width = std::max(item.width, x - item.x + 1);
			item.height = std::max(item.height, y - item.y + 1);
		}
	}
	return grid;
}

// The quest log is entered on a quest: its act is said as that is read.
bool ActBar(const Entry& entry) { return entry.kind == Kind::Tabs && ActTabs::QuestLog(NativeWidgets::ReadName(entry.panel)); }

// A widget of several places, by the rectangles of its first and its last.
bool AddCells(Entry entry, GridJump::Grid grid) {
	if (grid.width < 1 || grid.height < 1) return false;
	const auto first = NativePointer::RectAt(entry.widget, Selection(entry, {0, 0}, grid.height));
	const auto last = NativePointer::RectAt(entry.widget, Selection(entry, {grid.width - 1, grid.height - 1}, grid.height));
	if (!first || !last || (grid.width * grid.height > 1 && *first == *last) || !OnScreen(*first) || !OnScreen(*last)) return false;
	entry.cells = true;
	g_targets.push_back({entry.widget, ToRect(Union(*first, *last)), std::move(grid)});
	g_targets.back().listed = entry.kind == Kind::InventoryGrid;
	g_targets.back().panel = entry.panel;
	g_targets.back().fromBottom = entry.belt;
	g_targets.back().aside = ActBar(entry);
	g_entries.push_back(std::move(entry));
	return true;
}

// A widget's own rectangle, placed by those of the widgets it is drawn in (legacy layouts
// place every widget by plain offsets; live 2026-11-11, docs/legacy-graphics.md).
// The widget it is drawn in may be anchored (the panel: -320,-240 from the screen's middle), so
// the place is taken from a widget beside it that the game does give a focus rectangle.
std::optional<NativeUi::Rect> PlacedRect(uintptr_t widget) {
	auto rect = NativeUi::LocalRect(widget);
	if (!rect || rect->width <= 0 || rect->height <= 0) return std::nullopt;
	uintptr_t outer = NativeUi::Parent(widget);
	for (int depth = 0; outer && depth < MaxDepth; ++depth, outer = NativeUi::Parent(outer)) {
		for (const uintptr_t beside : NativeUi::Children(outer)) {
			const auto focus = NativeUi::Visible(beside) ? NativePointer::RectAt(beside, NativeUi::FocusSelection(beside)) : std::nullopt;
			const auto own = focus ? NativeUi::LocalRect(beside) : std::nullopt;
			if (!own) continue;
			rect->x += focus->x - own->x;
			rect->y += focus->y - own->y;
			return rect;
		}
		const auto around = NativeUi::LocalRect(outer);
		if (!around) return std::nullopt;
		rect->x += around->x;
		rect->y += around->y;
	}
	return std::nullopt;
}

void Collect(uintptr_t widget, uintptr_t panel, uintptr_t tab, uintptr_t view, int depth, bool inBar = false) {
	if (!widget || depth > MaxDepth || g_entries.size() >= MaxEntries || !NativeUi::Visible(widget)) return;
	Entry entry;
	entry.widget = widget;
	entry.panel = panel;
	entry.tab = tab;
	entry.view = view;
	entry.name = NativeWidgets::ReadName(widget);
	// A template container of the layouts, not a part of the menu.
	if (entry.name == "Templates") return;
	if (std::ranges::find(LoaderIcons, entry.name) != std::end(LoaderIcons)) return;
	const auto type = NativeUi::Classify(widget);
	// A townsperson's dialogue has a catcher alone until their answer is drawn. It has no words, and the cursor stayed on it.
	if (type.name == Catcher && NativeWidgets::ReadName(panel) == NpcDialog) return;
	entry.kind = type.kind;
	entry.type = type.name;
	const bool barPart = inBar || type.name == ScrollBar;
	bool whole = false; // nothing inside it is a place of its own
	if (type.kind == Kind::InventoryGrid) {
		whole = AddCells(entry, ReadGrid(widget));
	} else if (type.name == "BeltWidget") {
		entry.belt = true;
		// The rows above the bottom one are places while the belt is drawn in full.
		const int slots = NativeBeltRows::Expanded(widget) ? NativeBeltRows::Slots(widget) : 0;
		whole = AddCells(entry, {NativeBeltRows::Columns, slots ? slots / NativeBeltRows::Columns : 1, {}});
	} else if (type.kind == Kind::Tabs) {
		if (const int tabs = NativeUi::TabCount(widget); tabs > 1) whole = AddCells(entry, {tabs, 1, {}});
	}
	// A slider and an option that steps are one place each: their arrows are
	// what the left and right arrow keys click, not places of their own.
	const bool steps = NativeValueControls::Of(widget) != NativeValueControls::Kind::None;
	// The legacy character sheet has no stop on its rows: each label is one.
	const bool label = CharacterStats::LabelRow(widget, panel);
	const bool control =type.kind == Kind::Button || type.kind == Kind::Toggle || type.kind == Kind::ListItem
		|| type.kind == Kind::Focusable || type.kind == Kind::InventorySlot || type.kind == Kind::InventoryItem
		|| type.kind == Kind::Tabs || type.kind == Kind::StatButton || type.kind == Kind::TabButton
		|| type.kind == Kind::ValueControl || type.kind == Kind::QuestButton || type.kind == Kind::TextInput
		|| label;
	if (!whole && control && type.name != "BeltWidget") {
		// A row of a list that scrolls is a place wherever the scroll has drawn it; FrameLists sorts them out.
		auto rect = NativePointer::RectAt(widget, NativeUi::FocusSelection(widget));
		if (const auto figure = rect ? NativeClassChoice::LegacyTarget(widget, *rect) : std::nullopt) rect = figure;
		// A label is no stop of the game's and has no focus rectangle: its own stands for it.
		if (label) ++g_labels;
		if (!rect && label && (rect = PlacedRect(widget))) { entry.point = *rect; ++g_labelsPlaced; }
		if (rect && (view || OnScreen(*rect))) {
			// A row of the hire list is a place, and so is each skill icon and the
			// price drawn inside it (the user, 2026-10-01: "the player should be able
			// to highlight the individual skill icons"). The row's place is its name
			// and level, the part left of its first icon: whole, it was dropped as what
			// its icons stand in (Thin; MEASURED 2026-09-30, no place for the name),
			// and the pointer in its middle was on the first icon's edge.
			if (type.kind == Kind::ListItem && NativeWidgets::ReadName(panel) == HirePanel) {
				int left = rect->x + rect->width;
				for (const uintptr_t child : NativeUi::Children(widget)) {
					if (!NativeUi::Visible(child) || NativeUi::Classify(child).name != "HirelingSkillIconWidget") continue;
					if (const auto icon = NativePointer::RectAt(child, NativeUi::FocusSelection(child))) left = std::min(left, icon->x);
				}
				if (left - rect->x >= rect->height) rect->width = left - rect->x;
				entry.point = *rect;
			}
			// The skills of a skill tree, and of the list of skills, stand together:
			// a step from one lands on another before it lands on a tab beside them.
			const bool skill = NativeSkillIcons::InTree(widget) || NativeSkillIcons::InList(widget);
			// So do the "+" of the attributes, or a step passes from one to the column beside them.
			const uintptr_t group = skill ? NativeUi::Parent(widget) : type.kind == Kind::StatButton ? entry.panel : view;
			g_targets.push_back({widget, ToRect(*rect), {}, group});
			g_targets.back().listed = skill || type.kind == Kind::InventoryItem
				|| (type.kind == Kind::InventorySlot && NativeUi::EquipmentItemPresence(widget) == NativeUi::ItemPresence::Occupied);
			g_targets.back().panel = panel;
			g_targets.back().aside = WayOut(entry.name) || entry.name.starts_with(LoaderPrefix) || entry.name.starts_with(SwapPrefix) || ActBar(entry)
				|| (type.kind == Kind::TabButton && NativeWidgets::ReadName(entry.panel) == "SkillsTreePanel");
			g_targets.back().scrollBar = barPart;
			g_entries.push_back(entry);
		}
	}
	if (whole || steps) return;
	const uintptr_t inside = type.kind == Kind::TabButton ? widget : tab;
	const uintptr_t scrolls = ListType(type.name) ? widget : view;
	for (const uintptr_t child : NativeUi::Children(widget)) Collect(child, panel, inside, scrolls, depth + 1, barPart);
}

void Drop(const std::vector<bool>& drop) {
	size_t kept = 0;
	for (size_t i = 0; i < g_targets.size(); ++i) {
		if (drop[i]) continue;
		if (kept != i) { g_targets[kept] = std::move(g_targets[i]); g_entries[kept] = std::move(g_entries[i]); }
		++kept;
	}
	g_targets.resize(kept);
	g_entries.resize(kept);
}

// The bar of a list that scrolls, of the panel's (list_bars.h). Only a list too long for its frame shows one.
uintptr_t BarOf(uintptr_t view, uintptr_t panel) {
	std::vector<uintptr_t> views{view}, bars;
	std::vector<ListBars::Span> spans(1);
	std::vector<int> lefts;
	for (size_t i = 0; i < g_entries.size(); ++i) {
		const auto& entry = g_entries[i];
		if (entry.panel != panel) continue;
		const auto& rect = g_targets[i].rect;
		if (entry.type == ScrollBar) { bars.push_back(entry.widget); lefts.push_back(rect.x); }
		else if (entry.view && !g_targets[i].scrollBar) {
			const auto at = static_cast<size_t>(std::ranges::find(views, entry.view) - views.begin());
			if (at == views.size()) { views.push_back(entry.view); spans.emplace_back(); }
			auto& span = spans[at];
			span = span.right ? ListBars::Span{std::min(span.left, rect.x), std::max(span.right, rect.x + rect.width)} : ListBars::Span{rect.x, rect.x + rect.width};
		}
	}
	const auto bar = ListBars::BarOf(spans, 0, lefts);
	return bar ? bars[*bar] : 0;
}

// The rows of each list are seen through the span of its bar and the bar's two arrows, which
// runs as tall as the list. The rows' rectangles have the scroll in them (MEASURED 2026-11-04:
// three notches moved a row 200 pixels up). The cursor scrolls, so a bar with rows is no place of
// its own, nor is one on a panel with other non-aside controls (an empty character list); without
// any, as in Advanced Stats, it is the one thing there is to stand on.
void FrameLists() {
	std::vector<bool> drop(g_targets.size(), false);
	std::vector<uintptr_t> framed;
	g_lists = false;
	for (size_t i = 0; i < g_entries.size(); ++i) {
		const uintptr_t view = g_entries[i].view;
		if (!view || std::find(framed.begin(), framed.end(), view) != framed.end()) continue;
		framed.push_back(view);
		const uintptr_t bar = BarOf(view, g_entries[i].panel);
		const auto ofBar = [bar](const Entry& entry) { return bar && (entry.widget == bar || NativeUi::Parent(entry.widget) == bar); };
		MenuCursor::Rect span{};
		bool rows = false;
		for (size_t j = 0; j < g_entries.size(); ++j) {
			if (!ofBar(g_entries[j])) { rows = rows || g_entries[j].view == view; continue; }
			const auto& rect = g_targets[j].rect;
			const int top = span.height ? std::min(span.y, rect.y) : rect.y;
			const int bottom = std::max(span.y + span.height, rect.y + rect.height);
			span = {rect.x, top, rect.width, bottom - top};
		}
		for (size_t j = 0; j < g_entries.size(); ++j) {
			auto& target = g_targets[j];
			if (ofBar(g_entries[j])) drop[j] = rows;
			else if (g_entries[j].view != view) continue;
			else if (span.height) { target.frame = {target.rect.x, span.y, target.rect.width, span.height}; g_lists = true; }
			// With no bar nothing can bring it in, so what is off the screen stays off.
			else drop[j] = !OnScreen({target.rect.x, target.rect.y, target.rect.width, target.rect.height});
		}
	}
	Drop(drop);
	Drop(MenuCursor::IdleScrollBars(g_targets));
}

// A belt of more than one row is drawn in full while it is in the menu, so the
// rows above the bottom one are there to be reached and clicked. The game's
// own "show belt" does it; one the player turned on is left as it is.
void ShowBelt(const D2RL::PluginContext* context, uintptr_t belt) {
	if (g_beltShown || NativeBeltRows::Slots(belt) <= NativeBeltRows::Columns) return;
	const auto shown = NativeBeltRows::Shown();
	if (!shown || *shown) return;
	g_beltShown = NativeBeltRows::ToggleShown(context) && NativeBeltRows::Shown().value_or(false);
}

// True for a panel that takes every click, whatever is drawn under it.
bool Covers(uintptr_t panel) {
	for (const uintptr_t shade : NativeUi::Children(panel)) {
		if (!NativeUi::Visible(shade) || NativeUi::Classify(shade).name != Shade) continue;
		for (const uintptr_t child : NativeUi::Children(shade))
			if (NativeUi::Visible(child) && NativeUi::Classify(child).name == Catcher) return true;
	}
	return false;
}

// A slot of the belt takes a click on the cell drawn in the top left of its
// rectangle, which holds the space between the cells as well and, drawn in
// full, the belt's cap. The belt's own hit test says which point is the slot's.
NativeUi::Rect BeltPoint(uintptr_t belt, int slot, const NativeUi::Rect& rect) {
	constexpr int Parts[][2] = {{2, 2}, {2, 3}, {3, 3}, {4, 4}};
	for (const auto& part : Parts) {
		const NativeUi::Cell point{rect.x + rect.width / part[0], rect.y + rect.height / part[1]};
		if (NativeBeltRows::SlotAt(belt, point) == slot) return {point.x - 1, point.y - 1, 2, 2};
	}
	return rect;
}

}

uint64_t Pack(Cell cell) {
	return static_cast<uint32_t>(cell.x) | (static_cast<uint64_t>(static_cast<uint32_t>(cell.y)) << 32);
}

// A place drawn off the screen cannot be pointed at. MEASURED 2026-09-27: the
// main menu's bar of tabs is drawn at y = -130 when there is one tab to show,
// the pointer stayed where it was, and the click went to what was under it.
bool OnScreen(const NativeUi::Rect& rect) {
	return MenuMouse::Within({rect.x + rect.width / 2, rect.y + rect.height / 2});
}

// A place of several as the game counts it. The belt counts its slots from the
// bottom row up, four to a row (native_belt_rows.h); a grid of items and a bar
// of tabs count from the top left, as the cursor does.
uint64_t Selection(const Entry& entry, Cell cell, int rows) {
	return entry.belt ? Pack({cell.x + NativeBeltRows::Columns * (rows - 1 - cell.y), 0}) : Pack(cell);
}

// The game's "show belt" is turned off again if it was turned on from here.
void HideBelt(const D2RL::PluginContext* context) {
	if (!g_beltShown) return;
	g_beltShown = false;
	if (NativeBeltRows::Shown().value_or(false)) (void)NativeBeltRows::ToggleShown(context);
}

uintptr_t FindNamed(uintptr_t widget, std::string_view name, bool byType, int depth) {
	if (!widget || depth > MaxDepth || !NativeUi::Visible(widget)) return 0;
	if ((byType ? NativeUi::Classify(widget).name : NativeWidgets::ReadName(widget)) == name) return widget;
	for (const uintptr_t child : NativeUi::Children(widget))
		if (const uintptr_t found = FindNamed(child, name, byType, depth + 1)) return found;
	return 0;
}

// The open menu, read again. The panels that are open and shown, oldest first;
// under a modal only the modal, which takes every click until it is answered.
std::string Build(const D2RL::PluginContext* context) {
	g_cost = {};
	const auto start = Clock::now();
	g_entries.clear();
	g_targets.clear();
	g_labels = g_labelsPlaced = 0;
	struct Open { uintptr_t panel; std::string name; };
	std::vector<Open> shown;
	const auto panels = NativeUi::Panels();
	for (const auto& name : PanelState::OpenPanels()) {
		if (PanelState::NotMenu(name)) continue;
		if (name == LoaderNotifications::Panel) {
			const auto panel = NativeWidgets::FindPanel(name);
			if (panel && NativeUi::Visible(panel)) shown.push_back({panel, name});
			continue;
		}
		for (const uintptr_t panel : panels) {
			if (NativeWidgets::ReadName(panel) != name || !NativeUi::Visible(panel)) continue;
			shown.push_back({panel, name});
			break;
		}
	}
	g_cover.clear();
	for (size_t i = shown.size(); i-- > 0;) {
		const bool alone = DialogAnswer::Is(shown[i].name) || shown[i].name == DropdownList
			|| shown[i].name == LoaderNotifications::Panel;
		if (!alone && !Covers(shown[i].panel)) continue;
		g_cover = shown[i].name;
		// What it covers is out of reach; a tab of the options opened after it is part of it.
		if (alone) shown = {shown[i]};
		else shown.erase(shown.begin(), shown.begin() + static_cast<std::ptrdiff_t>(i));
		break;
	}
	g_front = {};
	std::string menu;
	bool items = false;
	size_t asked = 0; // the choices of the NPC's dialogue that are drawn
	for (const auto& open : shown) {
		// Hiring with a mercenary already in service, the NPC asks before it is
		// replaced, and the two answers are drawn over the hire list as choices of
		// its own dialogue (MEASURED 2026-09-30 12:19:28: two rows at 169,282 and
		// 169,306, 480 wide, over the row that was chosen). The list stays drawn
		// under them, but a click on it takes the question away: each time the
		// cursor went from Close to a row, its click of the row ended the question
		// (12:14:17, OpenPanel HireMenuPanel 190 ms after). While the dialogue
		// offers a choice the list is not the cursor's.
		if (open.name == HirePanel && asked) continue;
		menu += open.name;
		menu += ' ';
		// A speech scrolls by itself while it is heard: its bar is nothing to stand on, and has no words.
		if (std::find(std::begin(SpeechPanels), std::end(SpeechPanels), open.name) != std::end(SpeechPanels)) continue;
		items = items || open.name.find("Inventory") != std::string::npos;
		const size_t before = g_entries.size();
		uintptr_t from = open.panel;
		if (open.name == MultiplayerWindow::Panel && (g_front = MultiplayerWindow::FrontOf(open.panel)).widget) {
			from = g_front.widget;
			g_cover = g_front.name;
			menu += g_front.name + ' ';
		}
		Collect(from, open.panel, 0, 0, 0);
		if (open.name == NpcDialog) asked = g_entries.size() - before;
	}
	// The belt is the HUD's, and is where potions are put from the inventory.
	const uintptr_t hud = items ? NativeWidgets::FindPanel(Hud) : 0;
	if (const uintptr_t belt = hud && NativeUi::Visible(hud) ? FindNamed(hud, "BeltWidget", true, 0) : 0) {
		ShowBelt(context, belt);
		Collect(belt, hud, 0, 0, 0);
	} else HideBelt(context);
	const auto walked = Clock::now();
	FrameLists();
	Drop(MenuCursor::Overlaid(g_targets));
	const auto thinned = Clock::now();
	if (!MenuCursor::Same(g_targets, g_mended)) {
		g_links = MenuCursor::Mend(g_targets);
		MenuLinks::Add(g_entries, g_targets, g_links);
		g_mended = g_targets;
	}
	g_cost.walk = Ms(start, walked);
	g_cost.thin = Ms(walked, thinned);
	g_cost.mend = Ms(thinned, Clock::now());
	return menu;
}

std::string Dialog() {
	const auto& open = PanelState::OpenPanels();
	for (auto name = open.rbegin(); name != open.rend(); ++name) {
		if (!DialogAnswer::Is(*name)) continue;
		if (const uintptr_t panel = NativeWidgets::FindPanel(*name); panel && NativeUi::Visible(panel)) return *name;
	}
	return {};
}

const Entry* EntryOf(uintptr_t widget) {
	for (const auto& entry : g_entries) if (entry.widget == widget) return &entry;
	return nullptr;
}
// Where the pointer goes for a place: the middle of the control, of the whole
// item, or of the cell. With an item in hand the game's own rectangle for the
// cell is where the pointer has to be for the item to begin on that cell.
std::optional<NativeUi::Rect> PointerRect(const Entry& entry, const Place& place, bool holding) {
	if (!entry.cells && entry.point.width > 0) return entry.point;
	if (!entry.cells) {
		const auto rect = NativePointer::RectAt(entry.widget, NativeUi::FocusSelection(entry.widget));
		if (const auto figure = rect ? NativeClassChoice::LegacyTarget(entry.widget, *rect) : std::nullopt) return figure;
		return rect;
	}
	const auto* target = MenuCursor::Find(g_targets, entry.widget);
	const uint64_t selection = Selection(entry, place.anchor, target ? target->grid.height : 1);
	const auto first = NativePointer::RectAt(entry.widget, selection);
	if (first && entry.belt) return BeltPoint(entry.widget, static_cast<int>(selection), *first);
	if (!first || holding) return first;
	const int item = target ? GridJump::ItemAt(target->grid, place.anchor) : GridJump::Empty;
	if (item == GridJump::Empty) return first;
	const auto& found = target->grid.items[static_cast<size_t>(item)];
	const auto last = NativePointer::RectAt(entry.widget, Pack({found.x + found.width - 1, found.y + found.height - 1}));
	return last ? Union(*first, *last) : *first;
}

// As the tab's own reader says it, so that turning to it and landing on it name one tab.
std::string TabText(const Entry& bar, int tab) {
	const std::string caption = NativeWidgets::ReadText(NativeWidgets::FindChild(bar.widget, "Text" + std::to_string(tab)));
	return TabReader::Caption(bar.panel, tab, caption.empty() ? TabReader::PageName(tab) : UiText::Clean(caption));
}

uintptr_t ItemAt(const Entry& entry, const Place& place) {
	if (entry.kind == Kind::InventoryGrid) return NativeUi::GridItemAt(entry.widget, {place.anchor.x, place.anchor.y}).item;
	if (entry.kind == Kind::InventorySlot) return NativeUi::EquipmentItem(entry.widget);
	return entry.belt ? NativeUi::BeltItem(entry.widget).item : 0;
}

// What a place is called when no reader has called it anything.
std::string Name(const Entry& entry, const Place& place) {
	if (InventoryPlace::ShowsCarriedGold(entry.name))
		if (auto gold = InventoryPlace::CarriedGold(); !gold.empty()) return gold;
	if (entry.kind == Kind::InventoryGrid) {
		const auto slot = NativeUi::GridItemAt(entry.widget, {place.anchor.x, place.anchor.y});
		if (slot.item) return NativeGroundItems::ItemBaseName(slot.item);
		char phrase[64]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().gridCell, place.anchor.y + 1, place.anchor.x + 1);
		return phrase;
	}
	if (entry.kind == Kind::Tabs) {
		const int tab = entry.cells ? place.anchor.x : NativeUi::SelectedTab(entry.widget);
		if (tab >= 0) return TabText(entry, tab);
	}
	// By the pane, which names only the quests the player has: the icon's own name is there for all of them.
	if (entry.kind == Kind::QuestButton) {
		const auto quest = UiText::Describe(NativeUi::Snapshot(entry.panel, entry.widget));
		return ControlPhrase::Say({.name = quest.body.empty() ? quest.option : quest.body, .detail = quest.body.empty() ? "" : quest.option});
	}
	if (entry.kind == Kind::InventorySlot) {
		const uintptr_t item = NativeUi::EquipmentItem(entry.widget);
		return item ? NativeGroundItems::ItemBaseName(item) : std::string(Strings::Current().slotEmpty);
	}
	if (entry.belt) {
		// The slot the cursor is on, which the belt is read at while the cursor stands in for the focus.
		const auto slot = NativeUi::BeltItem(entry.widget);
		return slot.item ? NativeGroundItems::ItemBaseName(slot.item) : std::string(Strings::Current().slotEmpty);
	}
	// A skill's icon has no text of its own; the text under it is its level.
	if (auto skill = NativeSkillIcons::Name(entry.widget); !skill.empty()) return skill;
	// The hire list's skill icons and gold lines: by the skill, and by the game's words with the amount.
	if (auto hire = HireStats::Said(entry.widget, entry.panel); !hire.empty()) return hire;
	// A class's figure is called by the class's key in the string table.
	if (NativeClassChoice::IsFigure(entry.widget)) {
		std::string name = UiText::Clean(Localization::Text(entry.name));
		if (name.empty()) name = entry.name;
		const bool taken = NativeClassChoice::Taken(NativeClassChoice::Of(entry.widget));
		return ControlPhrase::Say({std::move(name), {}, {}, {taken ? Strings::Current().checked : ""}});
	}
	const auto readout = UiText::Describe(NativeUi::Snapshot(entry.widget, entry.widget));
	std::string text = !readout.option.empty() ? readout.option : readout.body;
	if (text.empty()) text = UiText::Clean(NativeWidgets::ReadText(entry.widget));
	if (!text.empty()) return ControlPhrase::Spoken(text);
	// It draws no words. Its name is the game's own ("CommunityLinkButton"), which is never said.
	return entry.kind == Kind::Button ? Strings::Current().roleButton : entry.kind == Kind::TextInput ? Strings::Current().roleTextField : std::string{};
}

void Census(const D2RL::PluginContext* context, const std::string& menu, bool nearest) {
	const auto client = MenuMouse::ClientSize();
	const bool clipped = UiCanvas::Clipped({client.x, client.y});
	AsyncLog::InfoF(context, "[cursor] menu: %s-- %zu things%s%s (client %dx%d%s)", menu.c_str(), g_targets.size(),
		g_cover.empty() ? "" : ", all of it ", g_cover.c_str(), client.x, client.y,
		clipped ? ", smaller than 1280x720" : "");
	if (g_labels) AsyncLog::InfoF(context, "[cursor] %d labels with no stop of the game's, %d given a place", g_labels, g_labelsPlaced);
	for (size_t i = 0; i < g_targets.size(); ++i) {
		const auto& target = g_targets[i];
		AsyncLog::InfoF(context, "[cursor] thing %s (%s) rect %d,%d %dx%d cells %dx%d items %zu frame %d+%d", g_entries[i].name.c_str(),
			g_entries[i].type.c_str(), target.rect.x, target.rect.y, target.rect.width, target.rect.height,
			target.grid.width, target.grid.height, target.grid.items.size(), target.frame.y, target.frame.height);
	}
	if (!nearest) return;
	constexpr const char* Ways[] = {"left", "right", "up", "down"};
	for (const auto& link : g_links) {
		const auto* from = EntryOf(link.from.widget);
		const auto* to = EntryOf(link.to.widget);
		AsyncLog::InfoF(context, "[cursor] a step made for what the arrows miss: from %s cell %d,%d %s to %s cell %d,%d",
			from ? from->name.c_str() : "?", link.from.anchor.x, link.from.anchor.y, Ways[static_cast<size_t>(link.direction)],
			to ? to->name.c_str() : "?", link.to.anchor.x, link.to.anchor.y);
	}
	const auto all = MenuCursor::Everything(g_targets);
	const auto reached = MenuCursor::Reachable(g_targets, MenuCursor::First(g_targets), g_links);
	size_t missed = 0;
	for (const auto& place : all) {
		if (std::find(reached.begin(), reached.end(), place) != reached.end()) continue;
		++missed;
		const auto* entry = EntryOf(place.widget);
		AsyncLog::WarnF(context, "[cursor] NOT REACHED by the arrows: %s cell %d,%d", entry ? entry->name.c_str() : "?",
			place.anchor.x, place.anchor.y);
	}
	AsyncLog::InfoF(context, "[cursor] %zu places, %zu not reached", all.size(), missed);
}

const std::vector<Entry>& Entries() { return g_entries; }
const std::vector<Target>& Targets() { return g_targets; }
const std::vector<MenuCursor::Link>& Links() { return g_links; }
const std::string& Cover() { return g_cover; }
const MultiplayerWindow::Front& Front() { return g_front; }
bool HasLists() { return g_lists; }
bool HasItems(uintptr_t panel) {
	return std::ranges::any_of(g_entries, [&](const Entry& entry) {
		return entry.panel == panel && !entry.belt && (entry.kind == Kind::InventoryGrid || entry.kind == Kind::InventorySlot || entry.kind == Kind::InventoryItem);
	});
}
const BuildCost& Cost() { return g_cost; }

void Clear() {
	g_entries.clear();
	g_targets.clear();
	g_links.clear();
	g_mended.clear();
	g_beltShown = false;
}
}
