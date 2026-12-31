#pragma once

#include "menu_cursor.h"
#include "multiplayer_window.h"
#include "native_ui.h"
#include "ui_text.h"

#include <D2RLPlugin/api.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The open menu as the keyboard's cursor finds it: every control, grid of items
// and bar of tabs of the panels that are open, where each is drawn, where the
// pointer goes for it and what it is called when no reader names it. Build reads
// it all again; nothing here moves the cursor or clicks. UI thread.
// docs/keyboard-play.md
namespace D2RAccess::MenuModel {
inline constexpr int MaxDepth = 32; // widgets inside widgets that are followed
inline constexpr uint64_t AfterClickMs = 250; // from a click to a look at what it changed

inline constexpr std::string_view Hud = "HUDPanel";
// The rows of an open dropdown, a panel of its own drawn over the menu it belongs to.
inline constexpr std::string_view DropdownList = "DropdownListContents";
// Dialogue that scrolls by itself while it is heard.
inline constexpr std::string_view SpeechPanels[] = {"ScrollSpeechPanel", "QuestLogSpeechPanel"};

struct Entry {
	uintptr_t widget = 0, panel = 0;
	uintptr_t tab = 0;  // the tab it is drawn inside, when it is inside one
	uintptr_t view = 0; // the list that scrolls it, when it is in one
	UiText::Kind kind = UiText::Kind::Other;
	bool cells = false; // several places: a grid of items, the belt, a bar of tabs
	bool belt = false;  // the belt, which counts its places from the bottom row up
	std::string name, type;
	NativeUi::Rect point{}; // where the pointer rests when that is not the middle of the control; no size when it is
};

// The menu as Build left it: what each thing is, and at the same index of
// Targets where it is for the cursor.
const std::vector<Entry>& Entries();
const std::vector<MenuCursor::Target>& Targets();
// The steps made for what the arrows alone would miss.
const std::vector<MenuCursor::Link>& Links();
// The panel that took the menu over, empty when none did.
const std::string& Cover();
// The panel in front of the loader's multiplayer window, which alone can be reached, named after both; widget 0 for none.
const MultiplayerWindow::Front& Front();
// The dialog that has the menu this moment, by its panel's name, without reading the menu again; "" when none has.
std::string Dialog();
// The item unit at a place of a grid, a slot or the belt; 0 for none. The belt's is the slot the cursor is on.
uintptr_t ItemAt(const Entry& entry, const MenuCursor::Place& place);
// Whether the menu has places for items, the belt apart: the inventory, the stash, a trade.
bool HasItems();
// Whether the menu has a list that scrolls, whose rows the arrows are the cursor's to walk.
bool HasLists();

// Reads the open menu again, and gives its panels by name, to tell one menu from the next.
std::string Build(const D2RL::PluginContext* context);
void Clear();
// The game's "show belt" is turned off again if Build turned it on.
void HideBelt(const D2RL::PluginContext* context);
// Every thing of the menu in the log. `nearest`: also what the arrows do not reach by where things are drawn.
void Census(const D2RL::PluginContext* context, const std::string& menu, bool nearest);

const Entry* EntryOf(uintptr_t widget);
// The first visible widget of that name, or with `byType` of that class, `widget` itself included.
uintptr_t FindNamed(uintptr_t widget, std::string_view name, bool byType, int depth);
bool OnScreen(const NativeUi::Rect& rect);
uint64_t Pack(GridJump::Cell cell);
uint64_t Selection(const Entry& entry, GridJump::Cell cell, int rows);
std::optional<NativeUi::Rect> PointerRect(const Entry& entry, const MenuCursor::Place& place, bool holding);
std::string TabText(const Entry& bar, int tab);
std::string Name(const Entry& entry, const MenuCursor::Place& place);

// Diagnostics: what reading the menu again costs, by part (the user,
// 2026-09-30: "slight lag when navigating any inventory screen"; HANDOFF).
using Clock = std::chrono::steady_clock;
inline double Ms(Clock::time_point from, Clock::time_point to) { return std::chrono::duration<double, std::milli>(to - from).count(); }
struct BuildCost { double walk = 0, grids = 0, thin = 0, mend = 0; int cells = 0; };
const BuildCost& Cost(); // of the last Build
}
