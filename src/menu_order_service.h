#pragma once

#include "menu_cursor.h"
#include "menu_order.h"

#include <D2RLPlugin/api.h>

#include <string>

// The set order (menu_order.h, front_menu_order.h) over the open menu as MenuModel built it: whether it has
// one, where a key goes, and the two settings of it. UI thread unless said.
namespace D2RAccess::MenuOrderService {
// After each MenuModel::Build. True when the number of characters changed since the main menu was last read.
bool Read(const D2RL::PluginContext* context);
// Whether the menu last read goes in a set order. Any thread.
bool Holds();
// Where the menu is entered. `games`: where the rule of the game's focus and the top left would enter it.
MenuCursor::Place Entrance(const MenuCursor::Place& games);
// The chosen character's row; widget 0 when the menu has none.
MenuCursor::Place Chosen();
struct Result { MenuOrder::Outcome outcome = MenuOrder::Outcome::Silent; MenuCursor::Place to; };
Result Press(const D2RL::PluginContext* context, const MenuCursor::Place& at, MenuOrder::Key key, bool held);
// "2/5": the place in its list; empty when it is in none.
std::string Position(const MenuCursor::Place& at);
// The visit to the menus ends: nothing is remembered into the next.
void Forget();

// Ctrl+S `menu-order`, on. Off, the arrows go by where things are drawn here too. Any thread.
bool Enabled();
void SetEnabled(bool on);
// Ctrl+S `menu-wrap`, on: a step past an end goes round, in these menus and the mod's settings list. Any thread.
bool Wrap();
void SetWrap(bool on);
}
