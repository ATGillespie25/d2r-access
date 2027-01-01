#include "menu_parts.h"

#include "async_log.h"
#include "front_part.h"
#include "game_session.h"
#include "generated/item_sizes.h"
#include "gold_part.h"
#include "inventory_cursor.h"
#include "inventory_place.h"
#include "item_hand_reader.h"
#include "item_part.h"
#include "menu_model.h"
#include "multiplayer_part.h"
#include "native_ground_items.h"
#include "native_list_rows.h"
#include "native_skill_icons.h"
#include "native_ui.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "speech_strings.h"
#include "rest_part.h"
#include "skill_tree_part.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iterator>
#include <utility>
#include <vector>

namespace D2RAccess::MenuParts {
namespace {
using MenuLayer::Spot;
using UiText::Kind;

// A panel goes to the first that owns it, and their lists stand in this order: what is drawn on the left first.
// Not constexpr: the tree's is another file's, which is in place before anything runs.
const MenuPart::Part Parts[] = {FrontPart::MainMenu, FrontPart::Difficulty, MultiplayerPart::Window, MultiplayerPart::Front, ItemPart::Items,
	SkillTreePart::Tree, GoldPart::Gold, RestPart::Dialogs};

std::atomic<bool> g_enabled{true}, g_wrap{true}, g_holds{false};
MenuLayer::Menu g_menu;
uint64_t g_session = 0;

Spot SpotOf(const Place& place) {
	const auto& entries = MenuModel::Entries();
	for (size_t i = 0; place.widget && i < entries.size(); ++i)
		if (entries[i].widget == place.widget) return {static_cast<int>(i), place.anchor};
	return {};
}
Place PlaceOf(const Spot& spot) {
	return spot ? Place{MenuModel::Entries()[static_cast<size_t>(spot.control)].widget, spot.cell, spot.cell} : Place{};
}
const char* NameOf(const Place& place) {
	const auto* entry = MenuModel::EntryOf(place.widget);
	return entry ? entry->name.c_str() : "nothing";
}

// The item in hand, by its size in the game's tables; a size of 0 is one they do not have.
MenuLayer::Hand ReadHand(const D2RL::PluginContext* context) {
	const auto held = InventoryCursor::Held(context);
	if (!held || !held->id) return {};
	const auto size = Generated::ItemSizeFor(held->code);
	return {true, size.width, size.height};
}

// What the parts are told of a control beyond its name.
void Fill(const D2RL::PluginContext* context, MenuView::Control& control, const MenuModel::Entry& entry, const MenuCursor::Target& target,
	bool handFull) {
	control.kind = entry.kind;
	control.rect = target.rect;
	control.disabled = NativeUi::Enabled(entry.widget) == false || NativeUi::ButtonDisabled(entry.widget) == true;
	control.value = NativeValueControls::Of(entry.widget) != NativeValueControls::Kind::None;
	if (entry.kind == Kind::ListItem) {
		const auto rows = NativeListRows::Of(entry.widget);
		control.chosen = rows && rows->chosen == rows->row;
	}
	control.grid = target.grid;
	const auto unit = [&](GridJump::Cell cell) {
		const auto item = NativeGroundItems::ItemUnitLabel(MenuModel::ItemAt(entry, {entry.widget, cell, cell}));
		ItemHandReader::NoteItem(item);
		return item.id;
	};
	for (const auto& item : control.grid.items) control.units.push_back(unit({item.x, item.y}));
	if (entry.kind == Kind::InventorySlot) control.units.push_back(unit({}));
	if (entry.kind == Kind::Tabs) {
		control.openTab = NativeUi::SelectedTab(entry.widget);
		if (control.openTab >= 0) control.text = MenuModel::TabText(entry, control.openTab);
		// The shared stash's page is drawn beside its tabs and is no control of the menu.
		if (const auto page = InventoryPlace::SharedPage(entry.panel); !page.empty()) control.text += ", " + page;
	}
	control.belt = entry.belt;
	if (entry.kind == Kind::InventoryItem) {
		if (const auto stack = NativeUi::StashSlotStackCount(entry.widget); stack.slot)
			control.stock = stack.shown ? std::max(1, std::atoi(stack.text.c_str())) : 0;
	}
	// What a held item would lie over is named by its tooltip's name where one was read.
	for (size_t i = 0; handFull && i < control.grid.items.size(); ++i) {
		const GridJump::Cell at{control.grid.items[i].x, control.grid.items[i].y};
		const auto under = MenuModel::ItemAt(entry, {entry.widget, at, at});
		const auto label = NativeGroundItems::ItemUnitLabel(under);
		auto name = ItemHandReader::RecallName(label);
		if (name.empty()) name = label.baseName;
		// A gem or rune in hand is placed by what the item under it can take.
		if (ItemHandReader::HoldsFiller() && label.id)
			if (const auto sockets = ItemHandReader::SocketsUnder(context, label.id, under); !sockets.empty())
				name += Strings::Current().listSeparator + sockets;
		control.names.push_back(std::move(name));
	}
	control.skill = NativeSkillIcons::Skill(entry.widget).value_or(-1);
	if (SkillTreePart::Tree.owns(control.panel)) SkillTreePart::Fill(context, control, entry);
}
}

std::span<const MenuPart::Part> Table() { return Parts; }

void Read(const D2RL::PluginContext* context) {
	if (const auto session = GameSession::Now().session; std::exchange(g_session, session) != session) g_menu.NewGame();
	const auto& entries = MenuModel::Entries();
	// Whose the menu is goes by its panels alone, so that one the layer does not have costs nothing more.
	std::vector<MenuView::Control> view;
	std::vector<bool> asks; // the controls of a part that asks before it acts, which does so in any menu
	uintptr_t panel = 0;
	std::string name;
	const MenuPart::Part* owner = nullptr;
	bool owned = g_enabled.load(), some = false;
	for (size_t i = 0; i < entries.size(); ++i) {
		if (entries[i].panel != panel) {
			name = NativeWidgets::ReadName(panel = entries[i].panel);
			// What stands in front of the multiplayer window is a menu of its own.
			if (name == MultiplayerWindow::Panel && MenuModel::Front().widget) name = MenuModel::Front().name;
			const auto part = std::ranges::find_if(Parts, [&](const auto& one) { return one.owns(name); });
			owner = part == std::end(Parts) ? nullptr : part;
			owned = owned && owner;
		}
		view.push_back({.panel = name, .name = entries[i].name});
		asks.push_back(owner && owner->check);
		some = some || asks.back();
	}
	if (!owned && !some) view.clear();
	const auto hand = owned && !view.empty() ? ReadHand(context) : MenuLayer::Hand{};
	for (size_t i = 0; i < view.size(); ++i)
		if (owned || asks[i]) Fill(context, view[i], entries[i], MenuModel::Targets()[i], hand.full);
	auto open = PanelState::OpenPanels();
	if (MenuModel::Front().widget) open.push_back(MenuModel::Front().name);
	g_menu.Read(Parts, std::move(view), open, hand);
	if (g_holds.exchange(g_menu.Holds()) != g_menu.Holds())
		AsyncLog::InfoF(context, "[cursor] the menu %s", g_menu.Holds() ? "goes in a set order" : "goes by where things are drawn");
}

bool Holds() { return g_holds.load(); }

Settled Settle(const Place& back, const Place& now) {
	const auto settled = g_menu.Settle(SpotOf(back), SpotOf(now), now.widget != 0);
	return {PlaceOf(settled.to), settled.same};
}

Result Entrance(const Place& games) {
	const auto move = g_menu.Entrance(SpotOf(games));
	return {move.outcome, PlaceOf(move.to)};
}

Result Press(const D2RL::PluginContext* context, const Place& at, MenuOrder::Key key, bool held) {
	const auto move = g_menu.Press(SpotOf(at), key, held, g_wrap.load());
	const Result result{move.outcome, PlaceOf(move.to)};
	constexpr const char* Keys[] = {"up", "down", "left", "right", "next list", "previous list", "first", "last"};
	constexpr const char* Did[] = {"moved", "stays, read again", "held at the end, silent", "no value here, read again", "behind a tab, which is clicked"};
	AsyncLog::InfoF(context, "[cursor] order %s%s: %s -> %s, %s", Keys[static_cast<size_t>(key)], held ? " held" : "", NameOf(at),
		NameOf(result.to), Did[static_cast<size_t>(result.outcome)]);
	return result;
}

Usable Next(const Place& at, bool back) {
	const auto usable = g_menu.Next(SpotOf(at), back);
	return {usable.kind, PlaceOf(usable.to), usable.say};
}

std::optional<Result> TurnTab(const Place& at, int delta) {
	const auto move = g_menu.TurnTab(SpotOf(at), delta);
	if (!move) return std::nullopt;
	return Result{move->outcome, PlaceOf(move->to)};
}

std::string Stand(const Place& at) {
	if (!g_menu.Holds()) { g_menu.Leave(); return {}; }
	return g_menu.Stand(SpotOf(at));
}

bool Turning() { return g_menu.Turning(); }
void GiveUp() { g_menu.GiveUp(); }
std::string Line(const Place& at) { return g_menu.Line(SpotOf(at)); }
std::string Where(const Place& at) { return g_menu.Where(SpotOf(at)); }
bool Step(const Place& at, bool up, const MenuPart::Press& press) { return g_menu.Step(SpotOf(at), up, press); }
MenuLayer::Acted Act(const Place& at, const MenuPart::Press& press) { return g_menu.Act(SpotOf(at), press); }
std::string Follow(const Place& at, uint64_t now) { return g_menu.Follow(SpotOf(at), now); }
void KeysUp() { g_menu.KeysUp(); }
void Unask() { g_menu.Unask(); }
bool Asking() { return g_menu.Asking(); }
MenuLayer::Acted Asked(MenuOrder::Id stop, const MenuPart::Check& check, uint64_t now, bool more, std::span<const std::string> open) {
	return g_menu.Asked(stop, check, {}, now, more, open);
}
bool Answerable(MenuOrder::Id stop, uint64_t state, uint64_t now) { return g_menu.Answerable(stop, state, {}, now); }
bool Standing(MenuOrder::Id stop) { return g_menu.Standing(stop); }
void Over(std::span<const std::string> open) { g_menu.Over(open); }
bool MoreOwed(MenuOrder::Id stop) { return g_menu.MoreOwed(stop); }
void Told() { g_menu.Told(); }
bool AtOnce(const Place& at) { return g_menu.AtOnce(SpotOf(at)); }

void Census(const D2RL::PluginContext* context) {
	for (const size_t i : g_menu.Lost())
		AsyncLog::WarnF(context, "[cursor] in no part's list, so in one of its own at the end: %s", MenuModel::Entries()[i].name.c_str());
}

void Forget() {
	g_menu.Release();
	g_holds = false;
}

bool Enabled() { return g_enabled.load(); }
void SetEnabled(bool on) { g_enabled = on; }
bool Wrap() { return g_wrap.load(); }
void SetWrap(bool on) { g_wrap = on; }
}
