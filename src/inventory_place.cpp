#include "inventory_place.h"

#include "async_log.h"
#include "belt_reader.h"
#include "cube_state.h"
#include "npc_service.h"
#include "localization.h"
#include "menu_parts.h"
#include "native_ground_items.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "tab_reader.h"

#include <algorithm>
#include <cstdio>
#include <string_view>
#include <vector>

#include <windows.h>

namespace D2RAccess::InventoryPlace {
namespace {
using Phrase::Append;
using Phrase::Formatted;

struct InventoryContext {
	uintptr_t panel = 0;
	std::string name, title;
};
InventoryContext g_inventoryContext;
constexpr std::string_view NpcDialogPanel = "NpcDialogPanel";

// An equipment slot's location never changes, but the native read misses it
// while the game rebuilds the panel, and the label would then simply vanish.
// Widget names are stable across those rebuilds, so the last value seen under
// a name stands in for a failed read.
struct KnownSlot { std::string name; int location = 0; bool reported = false; };
std::vector<KnownSlot> g_slotLocations;

// The focus lands about 500 ms after the panel shows; until then the stash panel is
// focused with no widget, which is no readout (a tester, 2026-10-17: nothing said).
constexpr uint64_t StashFocusWaitMs = 1000;
uintptr_t g_stashShown = 0;
uint64_t g_stashShownAt = 0;
bool g_stashTold = false;
std::string g_sharedPage;

int SlotLocation(const D2RL::PluginContext* context, uintptr_t widget) {
	const int live = NativeUi::EquipmentLocation(widget);
	const auto name = NativeWidgets::ReadName(widget);
	if (name.empty()) return live;
	for (auto& known : g_slotLocations) {
		if (known.name != name) continue;
		if (live > 0) { known.location = live; known.reported = false; return live; }
		if (!known.reported) {
			known.reported = true;
			AsyncLog::InfoF(context, "[interaction] equipment location unreadable for %s; keeping %d",
				name.c_str(), known.location);
		}
		return known.location;
	}
	if (live > 0) g_slotLocations.push_back({name, live, false});
	return live;
}

// The label of the equipment slot a location belongs to, null when unknown.
const char* SlotName(int location) {
	const auto& labels = Strings::Current().equipmentSlots;
	return location > 0 && static_cast<size_t>(location) < labels.size() ? labels[location] : nullptr;
}

// The stash's withdraw button and the text box beside it that shows the open tab's gold.
constexpr std::string_view StashGoldButton = "gold_withdraw";
constexpr std::string_view StashPanel = "BankExpansionLayout";
constexpr std::string_view StashGoldBox = "gold_amount", StashGoldContainer = "basicstash_container";

// The digits of the stash's gold box, "" when it cannot be read.
std::string StashGold(const D2RL::PluginContext* context, uintptr_t panel) {
	uintptr_t box = NativeWidgets::FindChild(panel, StashGoldBox);
	if (!box) box = NativeWidgets::FindChild(NativeWidgets::FindChild(panel, StashGoldContainer), StashGoldBox);
	const std::string text = UiText::Clean(NativeWidgets::ReadText(box));
	std::string digits;
	for (const char c : text)
		if (c >= '0' && c <= '9') digits += c;
	static std::string logged;
	if (text != logged) {
		logged = text;
		AsyncLog::InfoF(context, "[stash] gold box=%d text=\"%s\" stat=%d", box ? 1 : 0, text.c_str(), NativeGroundItems::PlayerStashGold());
	}
	return digits;
}

// The stash tab the open panel shows, from its tab bars' selected labels.
StashCount::GoldTab StashTab(const D2RL::PluginContext* context, uintptr_t panel) {
	std::vector<std::string> selected;
	for (uintptr_t bar : NativeUi::FindControls(panel, UiText::Kind::Tabs))
		if (auto label = UiText::Clean(NativeUi::SelectedTabText(bar)); !label.empty()) selected.push_back(std::move(label));
	const auto tab = StashCount::TabOf(selected, UiText::Clean(Localization::Text("personal")), UiText::Clean(Localization::Text("shared")));
	static StashCount::GoldTab logged = StashCount::GoldTab::Unknown;
	static bool any = false;
	if (!any || tab != logged) {
		any = true;
		logged = tab;
		AsyncLog::InfoF(context, "[stash] gold tab=%s selected=\"%s\"", tab == StashCount::GoldTab::Personal ? "personal"
			: tab == StashCount::GoldTab::Shared ? "shared" : "unknown", selected.empty() ? "" : selected.front().c_str());
	}
	return tab;
}

// The trade window's two grids and the partner's name box (TradeLayoutHD.json).
constexpr std::string_view TradeGridUs = "grid_us", TradeGridThem = "grid_them", TradeNameThem = "name_them";

std::string TradePartner(uintptr_t panel) {
	return UiText::Clean(NativeWidgets::ReadText(NativeWidgets::FindChild(panel, TradeNameThem)));
}

std::string Title(uintptr_t panel) {
	if (NativeUi::Classify(panel).name == "TradePanel") {
		const auto partner = TradePartner(panel);
		return partner.empty() ? Localization::Text("NPCMenuTrade") : Formatted(Strings::Current().tradeWith, partner);
	}
	// A shop has no title of its own (VendorPanelLayoutHD.json): it is named by its vendor.
	if (NativeWidgets::ReadName(panel).find("Vendor") != std::string::npos) {
		const auto vendor = NpcService::NearestNpc();
		return vendor.empty() ? Strings::Current().shop : vendor;
	}
	// The player opened the stash and knows it: its tab and page are the news (a tester, 2026-10-17).
	if (NativeUi::Classify(panel).name == "BankPanel") return {};
	if (NativeWidgets::ReadName(panel) == CubeState::Panel) return CubeState::Name();
	const bool hireling = NativeWidgets::ReadName(panel) == "HirelingInventoryPanel";
	const auto localized = Localization::Text(hireling ? "MiniPanelHireinv" : "minipanelinv");
	return localized.empty() ? Strings::Current().inventory : localized;
}
}

// The shared stash's page, from the text between its arrows: the pages are no tab bar,
// RB and LB change only this box (BankExpansionLayoutHD.json StashNavigation). Empty
// on the other tabs, where it is hidden, and while it holds no page yet.
constexpr std::string_view SharedPagePath[] = {"SharedStashTabContainer", "StashNavigation", "CurrentSharedStashText"};
std::string SharedPage(uintptr_t panel) {
	uintptr_t box = NativeWidgets::FindChild(panel, StashGoldContainer);
	for (const auto name : SharedPagePath) box = NativeWidgets::FindChild(box, name);
	if (!box || !NativeUi::Visible(box)) return {};
	auto text = UiText::Clean(NativeWidgets::ReadText(box));
	return text.starts_with('@') ? std::string{} : text; // the layout's key, not yet a page
}

std::string CarriedGold() {
	const int gold = NativeGroundItems::PlayerGold();
	if (gold < 0) return {};
	char phrase[64]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().goldCarried, std::to_string(gold).c_str());
	return phrase;
}

// The button, and the amount beside it, which alone said only the number.
bool ShowsCarriedGold(std::string_view widget) { return widget == "gold_button" || widget == "gold_amount_tooltip"; }

bool IsInventory(UiText::Kind kind) {
	return kind == UiText::Kind::InventoryGrid || kind == UiText::Kind::InventorySlot || kind == UiText::Kind::InventoryItem;
}

bool PopupOverInventory(uintptr_t panel) {
	const auto name = NativeWidgets::ReadName(panel);
	if (name.ends_with("Modal")) return true;
	const auto& open = PanelState::OpenPanels();
	return name == NpcDialogPanel && std::find(open.begin(), open.end(), g_inventoryContext.name) != open.end();
}
uintptr_t Panel() { return g_inventoryContext.panel; }
void Leave() { g_inventoryContext = {}; }

std::string EmptyStashSlot(const D2RL::PluginContext* context, uintptr_t widget) {
	const auto stack = NativeUi::StashSlotStackCount(widget);
	if (!stack.slot || stack.shown) return {};
	const auto code = StashCount::CodeOfWidgetName(NativeWidgets::ReadName(widget));
	const auto classId = code ? NativeGroundItems::ClassOfCode(code) : std::nullopt;
	const auto name = classId ? NativeGroundItems::ClassLabel(*classId, 0).baseName : std::string{};
	if (name.empty()) return {};
	static uintptr_t logged = 0;
	if (logged != widget) {
		logged = widget;
		AsyncLog::InfoF(context, "[stash] empty slot code=%s name=\"%s\"", NativeWidgets::ReadName(widget).c_str(), name.c_str());
	}
	return StashCount::Empty(name, Strings::Current().stashSlotEmpty);
}

UiText::Readout Inventory(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeUi::Type& type) {
	if (g_inventoryContext.panel != focus.panel) {
		g_inventoryContext = {focus.panel, NativeWidgets::ReadName(focus.panel), Title(focus.panel)};
	}
	UiText::Readout result;
	result.context = g_inventoryContext.name;
	result.body = g_inventoryContext.title;
	Append(result.body, TabReader::Selected(focus.panel));
	if (g_inventoryContext.name == StashPanel) Append(result.body, SharedPage(focus.panel));
	// The cube is a place of its own, in its window or in the stash; the stash tab says whether a cube is open beside it.
	if (CubeState::IsGrid(g_inventoryContext.name, NativeWidgets::ReadName(focus.widget))) result.body = CubeState::Name();
	else if (g_inventoryContext.name == StashPanel) result.body = CubeState::WithStashStatus(context, result.body, focus.panel);
	if (type.kind == UiText::Kind::InventorySlot) Append(result.body, Strings::Current().equipment);
	else if (type.name == "BeltWidget") Append(result.body, Strings::Current().belt);
	// Whose offer alone, without the window's title: said after it, the next step cut it off (a tester, 2026-10-25).
	else if (const auto grid = NativeWidgets::ReadName(focus.widget); grid == TradeGridUs) result.body = Strings::Current().tradeYourOffer;
	else if (grid == TradeGridThem) {
		const auto partner = TradePartner(focus.panel);
		result.body = Formatted(Strings::Current().tradeTheirOffer, partner.empty() ? Strings::Current().tradePartnerUnknown : partner);
	}
	// Where the menu is in lists, the list's name heads it and a cell is asked for with backslash.
	const bool listed = MenuParts::Holds();
	if (listed) result.body.clear();
	result.focusKey = std::to_string(focus.widget) + ":" + std::to_string(NativeUi::FocusSelection(focus.widget));
	const auto cell = NativeUi::GridCell(focus.widget);
	if (cell.x >= 0 && !listed) {
		char phrase[100]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().gridCell, cell.y + 1, cell.x + 1);
		result.coordinates = phrase;
	}
	// The section in the body already says "equipment"; only a real slot name
	// is worth adding here. A slot with nothing else to say is covered in Tick.
	if (type.kind == UiText::Kind::InventorySlot)
		if (const char* slot = SlotName(SlotLocation(context, focus.widget))) Append(result.option, slot);
	return result;
}

std::string Destination(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeUi::Type& type) {
	if (type.kind == UiText::Kind::InventorySlot) {
		const char* slot = SlotName(SlotLocation(context, focus.widget));
		return slot ? slot : Strings::Current().equipment;
	}
	if (type.name == "BeltWidget") {
		const auto slot = NativeUi::BeltItem(focus.widget);
		const auto location = slot.known ? BeltReader::Location(slot.slot) : std::string{};
		return location.empty() ? Strings::Current().belt : location;
	}
	const auto cell = NativeUi::GridCell(focus.widget);
	if (cell.x < 0) return {};
	char phrase[100]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().gridCell, cell.y + 1, cell.x + 1);
	return phrase;
}

bool GoldAmount(const D2RL::PluginContext* context, NativeUi::Focus focus, UiText::Readout& readout) {
	// The inventory's gold button carries no text of its own -- MEASURED
	// 2026-09-20: [field] focus name="gold_button" ... text="" -- so landing
	// on it said only what the A button would do. The amount is a player
	// stat, read the same way a gold pile on the ground already is. It
	// REPLACES the label rather than joining it: "Drop Gold" is already the
	// A hint below, and a hint never leads the thing it acts on.
	const std::string focusName = NativeWidgets::ReadName(focus.widget);
	if (ShowsCarriedGold(focusName)) {
		if (auto gold = CarriedGold(); !gold.empty()) {
			readout.option = std::move(gold);
			return true;
		}
	}
	// Its gold box has no focusable part on the controller layouts, so the
	// withdraw button says the amount it acts on, the same way.
	else if (focusName == StashGoldButton) {
		std::string gold = StashGold(context, focus.panel);
		const auto tab = StashTab(context, focus.panel);
		// The gold stat is the personal stash's amount only.
		if (const int stat = NativeGroundItems::PlayerStashGold();
			gold.empty() && stat >= 0 && tab == StashCount::GoldTab::Personal) gold = std::to_string(stat);
		if (!gold.empty()) {
			char phrase[96]{};
			const auto& strings = Strings::Current();
			const char* format = tab == StashCount::GoldTab::Personal ? strings.goldPersonalStash
				: tab == StashCount::GoldTab::Shared ? strings.goldSharedStash : strings.goldStashed;
			std::snprintf(phrase, sizeof(phrase), format, gold.c_str());
			readout.option = phrase;
			return true;
		}
	}
	return false;
}

void TickStash(const D2RL::PluginContext* context, uint64_t now, NativeUi::Focus focus) {
	const uintptr_t panel = NativeWidgets::IsAvailable() ? NativeWidgets::FindPanel(StashPanel) : 0;
	if (!panel || !NativeUi::Visible(panel)) { g_stashShown = 0; g_sharedPage.clear(); return; }
	const auto page = SharedPage(panel);
	if (g_stashShown != panel) {
		g_stashShown = panel;
		g_stashShownAt = now;
		g_stashTold = false;
		g_sharedPage = page;
	}
	if (!g_stashTold && MenuParts::Holds()) {
		// The cursor's first words lead with the tab (item_lists.cpp).
		g_stashTold = true;
		g_sharedPage = page;
		return;
	}
	if (!g_stashTold) {
		if (!focus.widget && now - g_stashShownAt < StashFocusWaitMs) return;
		g_stashTold = true;
		g_sharedPage = page;
		if (focus.widget && focus.panel == panel) return; // a stash grid's own readout names its tab
		std::string text = Title(panel);
		for (const uintptr_t bar : NativeUi::FindControls(panel, UiText::Kind::Tabs))
			Append(text, UiText::Clean(NativeUi::SelectedTabText(bar)));
		Append(text, page);
		D2RAccess::AsyncLog::InfoF(context, "[stash] opened -> \"%s\"", text.c_str());
		ScreenReader::Lead(text);
		return;
	}
	if (page == g_sharedPage) return;
	// Back on the shared tab the page follows the tab's name; a new page cuts in.
	const bool turned = !page.empty() && !g_sharedPage.empty();
	g_sharedPage = page;
	if (page.empty()) return;
	D2RAccess::AsyncLog::InfoF(context, "[stash] shared page -> \"%s\"", page.c_str());
	ScreenReader::Speak(page, turned);
}

bool ShopOpen() {
	const auto& open = PanelState::OpenPanels();
	return std::find(open.begin(), open.end(), "VendorPanelLayout") != open.end();
}

StashCount::GoldTab OpenStashTab(const D2RL::PluginContext* context) {
	const uintptr_t panel = NativeWidgets::FindPanel(StashPanel);
	return panel ? StashTab(context, panel) : StashCount::GoldTab::Unknown;
}

void Reset() {
	g_inventoryContext = {};
	g_slotLocations.clear();
}
bool Owes() { return g_stashShown && !g_stashTold && GetTickCount64() < g_stashShownAt + StashFocusWaitMs; }
}
