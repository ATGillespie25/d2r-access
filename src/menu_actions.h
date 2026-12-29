#pragma once

#include "keyboard_menu.h"
#include "menu_mouse.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string_view>

// What the keys of an open menu do to it, the arrows apart: the clicks, the tab, page and
// menu beside, deleting a character, and the game's own sorting and filling of the belt.
// Each acts on where the cursor is (menu_cursor_service.h). UI thread. docs/keyboard-play.md
namespace D2RAccess::MenuActions {
// The mouse button stays down as long as the key that asked for it, 0 being the button's own, A or D.
void Click(const D2RL::PluginContext* context, uint64_t now, MenuMouse::Button button, ClickModifiers::Keys with, int key = 0);
// When the last of those came, 0 before the first.
uint64_t LastClick();
// A click on something else of the menu, after which the pointer goes back to the cursor's place.
void ClickWidget(const D2RL::PluginContext* context, uint64_t now, uintptr_t widget, uint64_t selection, const char* what);
void StepTab(const D2RL::PluginContext* context, uint64_t now, int delta);
// The shared stash's pages, by the native command. The game shows the page that
// results (InteractionReader::TickStash); at an edge nothing moves, so say it.
void StepPage(int delta, int pages);
void StepMenu(const D2RL::PluginContext* context, uint64_t now, int delta);
// The key for it. While a dialogue is open that is the dialogue, whatever is drawn under it: its
// words may have been left to the game's voice and not said at all (dialogue_voice.h).
void SayAgain(const D2RL::PluginContext* context, uint64_t now);
// Delete on a character of the list. The arrows would reach the game's button only by choosing
// every row on the way, and the button acts on the row chosen last (a player could not delete
// a character, 2026-11-03).
void DeleteRow(const D2RL::PluginContext* context, uint64_t now);
// On the character screen the pad's right stick up steps through the lines
// of stats, so J reads instead what the game's tooltip says of the line the
// cursor is on: a pad player cannot reach that at all (the user, 2026-09-28).
// False on any other panel.
bool SayStatTooltip(const D2RL::PluginContext* context, uint64_t now);

// See keyboard_menu.h; these three while a menu is up.
bool Press(const D2RL::PluginContext* context, std::string_view button);
bool Sort(const D2RL::PluginContext* context);
bool FillBelt(const D2RL::PluginContext* context);
// In play as well.
bool Screen(const D2RL::PluginContext* context, KeyboardMenu::GameScreen screen);
}
