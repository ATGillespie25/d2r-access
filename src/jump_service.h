#pragma once

#include "jump.h"
#include "play_command.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

// The jump keys in the game: each press makes the next thing of its kind the current target and says
// it, or that there is none. The character stays where it is. UI thread only. docs/current-target.md
namespace D2RAccess::JumpService {
void Register(const D2RL::PluginContext* context);
// Carries out the command of a jump key; any other is nothing to it.
void Run(const Play::Lifecycle& state, Play::Command command);
// `delta` 1 outward, -1 back. Always speaks; false when nothing was chosen, and the target is as it was.
bool Step(const Play::Lifecycle& state, Jump::Kind kind, int delta);
// The nearest, whatever was heard before and even when it is the target already; a step then goes on from it.
bool Nearest(const Play::Lifecycle& state, Jump::Kind kind);
void Reset() noexcept;
}
