#pragma once

#include "grid_jump.h"
#include "play_command.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The list of the mod's switches (settings_list.h): what is in it, stepping through it, and keeping it
// between sessions in d2r-access/settings.txt.
namespace D2RAccess::SettingsMenu {
void Register(const D2RL::PluginContext* context);
void Reset();
// The list is open and steps with the reading commands. Any thread.
bool IsOpen();
// Every update, `None` included: it also closes the list left unused and saves what changed. True when
// the command was the list's and is spent. UI thread.
bool Handle(Play::Command command, uint64_t now);
// An arrow of the keyboard over a menu, where the open list has them instead of the menu: up and down step, left and
// right lower and raise a value. UI thread.
void Arrow(GridJump::Direction direction, bool held, uint64_t now);
// Home and End over a menu: the first or last row of the open list. UI thread.
void Jump(bool last, uint64_t now);
// The pad's command for the list, or for the loot filter with the list shut. UI thread.
Play::Command PadCommand(bool inPlay);
}
