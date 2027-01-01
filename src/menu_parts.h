#pragma once

#include "menu_cursor.h"
#include "menu_layer.h"

#include <D2RLPlugin/api.h>

#include <optional>
#include <span>
#include <string>

// The table of the menu's parts, and the layer (menu_layer.h) over the open menu as MenuModel built it. It answers in
// places of the cursor; menu_cursor_service.h owns the cursor, lands it and speaks. UI thread unless said. docs/menus.md
namespace D2RAccess::MenuParts {
using MenuCursor::Place;

std::span<const MenuPart::Part> Table();
// After each MenuModel::Build.
void Read(const D2RL::PluginContext* context);
// Whether the layer has the menu last read: every open panel has a part. Otherwise the whole menu goes by where
// things are drawn (menu_nearest.h). Any thread.
bool Holds();

struct Settled { Place place; bool same = false; };
// Where the cursor is after the menu was read again (MenuLayer::Menu::Settle); widget 0 to enter the menu.
Settled Settle(const Place& back, const Place& now);
// `to` is where the cursor goes; with Turn, the tab to click for it.
struct Result { MenuOrder::Outcome outcome = MenuOrder::Outcome::Silent; Place to; };
// `games`: where the rule of the game's focus and the top left would enter it.
Result Entrance(const Place& games);
Result Press(const D2RL::PluginContext* context, const Place& at, MenuOrder::Key key, bool held);
// The cursor is there now, in this menu or in one that is not the layer's. The name of its list when that is news.
std::string Stand(const Place& at);
// A tab was clicked for the cursor, which Settle puts in its list once it is open.
bool Turning();
void GiveUp();

// U (MenuLayer::Menu::Next), with the place in the cursor's terms.
struct Usable { MenuLayer::Usable::Kind kind = MenuLayer::Usable::Kind::Unavailable; Place to; std::string say; };
Usable Next(const Place& at, bool back);

// Page Up and Down where the cursor's list is behind a tab: with Turn, the tab to click. Nothing where it is not.
std::optional<Result> TurnTab(const Place& at, int delta);

// From the part of the stop (menu_part.h). Line: its words, empty when the readers name it. Where: "2/5" and what goes
// with it, empty for no stop.
std::string Line(const Place& at);
std::string Where(const Place& at);
// Left or Right on a value of the part's own: true when it dealt with that.
bool Step(const Place& at, bool up, const MenuPart::Press& press);
// The questions of the layer (menu_ask.h), which stand with or without the parts having the whole menu. Act: what
// becomes of a press there. Follow: the rest of a question's words, once. AtOnce: Enter is the cursor's there before a
// key has moved it.
MenuLayer::Acted Act(const Place& at, const MenuPart::Press& press);
std::string Follow(const Place& at, uint64_t now);
void KeysUp();
void Unask();
bool Asking();
// The layer's asking for a press that is not the cursor's (MenuLayer::Menu::Asked and beside it).
MenuLayer::Acted Asked(MenuOrder::Id stop, const MenuPart::Check& check, uint64_t now, bool more, std::span<const std::string> open);
bool Answerable(MenuOrder::Id stop, uint64_t state, uint64_t now);
bool Standing(MenuOrder::Id stop);
void Over(std::span<const std::string> open);
bool MoreOwed(MenuOrder::Id stop);
void Told();
bool AtOnce(const Place& at);
// The controls no part has put in a list, in the log.
void Census(const D2RL::PluginContext* context);
// The visit to the menus ends.
void Forget();

// Ctrl+S `menu-order`, on. Off, every menu goes by where things are drawn. Any thread.
bool Enabled();
void SetEnabled(bool on);
// Ctrl+S `menu-wrap`, on: a step past an end goes round, in these menus and the mod's settings list. Any thread.
bool Wrap();
void SetWrap(bool on);
}
