#include "menu_order_service.h"

#include "async_log.h"
#include "front_menu_order.h"
#include "menu_model.h"
#include "native_list_rows.h"
#include "native_ui.h"
#include "native_value_controls.h"
#include "native_widgets.h"

#include <atomic>
#include <cstdio>
#include <optional>
#include <vector>

namespace D2RAccess::MenuOrderService {
namespace {
using MenuCursor::Place;
using MenuOrder::Id;

constexpr std::string_view CharacterPanel = "CharacterSelectPanel";

std::atomic<bool> g_enabled{true}, g_wrap{true}, g_holds{false};
std::optional<FrontMenuOrder::Screen> g_screen; // of the last Read
std::vector<uintptr_t> g_widgets;               // at the same index as the screen's ids
MenuOrder::Memory g_memory;
bool g_values = false;
Id g_chosen = 0;          // the row chosen when the main menu was last read
size_t g_characters = 0;  // and how many there were

Id IdOf(const Place& place) {
	for (size_t i = 0; g_screen && i < g_widgets.size(); ++i)
		if (g_widgets[i] == place.widget) return g_screen->ids[i];
	return 0;
}
Place PlaceOf(Id id) {
	for (size_t i = 0; id && g_screen && i < g_widgets.size(); ++i)
		if (g_screen->ids[i] == id) return {g_widgets[i], {}, {}};
	return {};
}
}

bool Read(const D2RL::PluginContext* context) {
	g_screen.reset();
	g_widgets.clear();
	g_values = false;
	const auto& entries = MenuModel::Entries();
	// Which screen it is goes by names alone, so that a long menu with no order costs nothing more.
	std::vector<FrontMenuOrder::Control> controls;
	uintptr_t panel = 0;
	std::string panelName;
	bool grids = false;
	for (size_t i = 0; i < entries.size(); ++i) {
		const auto& entry = entries[i];
		if (entry.panel != panel) panelName = NativeWidgets::ReadName(panel = entry.panel);
		grids = grids || entry.cells; // a grid has places of its own, which no list of controls holds
		controls.push_back({.panel = panelName, .name = entry.name, .rect = MenuModel::Targets()[i].rect});
	}
	if (g_enabled.load() && !grids && FrontMenuOrder::Read(MenuModel::Cover(), controls)) {
		for (size_t i = 0; i < entries.size(); ++i) {
			const auto& entry = entries[i];
			auto& control = controls[i];
			if (control.panel == CharacterPanel && entry.kind == UiText::Kind::ListItem) {
				control.character = true;
				const auto rows = NativeListRows::Of(entry.widget);
				control.chosen = rows && rows->chosen == rows->row;
			}
			control.disabled = NativeUi::Enabled(entry.widget) == false || NativeUi::ButtonDisabled(entry.widget) == true;
			g_values = g_values || NativeValueControls::Of(entry.widget) != NativeValueControls::Kind::None;
			g_widgets.push_back(entry.widget);
		}
		g_screen = FrontMenuOrder::Read(MenuModel::Cover(), controls);
	}
	if (g_holds.exchange(g_screen.has_value()) != g_screen.has_value())
		AsyncLog::InfoF(context, "[cursor] the menu %s", g_screen ? "goes in a set order" : "goes by where things are drawn");
	if (!g_screen || !g_screen->mainMenu) return false;
	// A row the game chose by itself, after a character was deleted, is where the list is come back to.
	if (g_screen->chosen && g_screen->chosen != g_chosen) {
		const Id at = g_memory.Entrance(g_screen->lists);
		g_memory.Stand(g_screen->lists, g_screen->chosen);
		g_memory.Stand(g_screen->lists, at);
		g_chosen = g_screen->chosen;
	}
	const bool changed = g_characters && g_screen->characters && g_characters != g_screen->characters;
	if (g_screen->characters) g_characters = g_screen->characters;
	return changed;
}

bool Holds() { return g_holds.load(); }

Place Entrance(const Place& games) {
	if (!g_screen) return games;
	if (g_screen->mainMenu) {
		// With no row marked as chosen, a row the game focuses is the one: landing on another would choose it.
		if (const auto row = MenuOrder::Find(g_screen->lists, IdOf(games)); !g_screen->chosen && g_screen->characters && row && !row->list)
			return games;
		return PlaceOf(g_memory.Entrance(g_screen->lists));
	}
	// A dialog opens afresh each time: nothing is remembered of the last.
	if (g_screen->gamesEntrance && MenuOrder::Find(g_screen->lists, IdOf(games))) return games;
	return PlaceOf(MenuOrder::Memory{}.Entrance(g_screen->lists));
}

Place Chosen() { return g_screen ? PlaceOf(g_screen->chosen) : Place{}; }

Result Press(const D2RL::PluginContext* context, const Place& at, MenuOrder::Key key, bool held) {
	if (!g_screen) return {};
	const auto move = MenuOrder::Press(g_screen->lists, IdOf(at), key, {g_wrap.load(), held, g_values}, g_memory);
	const Result result{move.outcome, move.outcome == MenuOrder::Outcome::Moved ? PlaceOf(move.to) : at};
	constexpr const char* Keys[] = {"up", "down", "left", "right", "next list", "previous list", "first", "last"};
	constexpr const char* Did[] = {"moved", "stays, read again", "held at the end, silent", "no value here, read again"};
	const auto name = [](const Place& place) {
		const auto* entry = MenuModel::EntryOf(place.widget);
		return entry ? entry->name.c_str() : "nothing";
	};
	AsyncLog::InfoF(context, "[cursor] order %s%s: %s -> %s, %s", Keys[static_cast<size_t>(key)], held ? " held" : "", name(at),
		name(result.to), Did[static_cast<size_t>(result.outcome)]);
	return result;
}

std::string Position(const Place& at) {
	if (!g_screen) return {};
	const auto position = MenuOrder::Find(g_screen->lists, IdOf(at));
	if (!position) return {};
	char text[32]{};
	std::snprintf(text, sizeof text, "%zu/%zu", position->stop + 1, position->count);
	return text;
}

void Forget() {
	g_screen.reset();
	g_widgets.clear();
	g_memory.Clear();
	g_holds = false;
	g_chosen = 0;
	g_characters = 0;
}

bool Enabled() { return g_enabled.load(); }
void SetEnabled(bool on) { g_enabled = on; }
bool Wrap() { return g_wrap.load(); }
void SetWrap(bool on) { g_wrap = on; }
}
