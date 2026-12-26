#pragma once

#include "play_command.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

// The console command `access-actions`: the first live tests of the game's own player commands.
namespace D2RAccess::KeyboardConsole {
void Register(const D2RL::PluginContext* context);
void Reset();
// Carries out one of the Test and Log commands. UI thread.
void Run(const Play::Lifecycle& state, Play::Command command);
}
