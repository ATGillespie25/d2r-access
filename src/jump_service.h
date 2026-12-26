#pragma once

#include "jump.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

// The jump keys in the game: each press makes the next thing of its kind the current target and says
// it, or that there is none. The character stays where it is. UI thread only. docs/current-target.md
namespace D2RAccess::JumpService {
void Register(const D2RL::PluginContext* context);
// `delta` 1 outward, -1 back. Always speaks; false when nothing was chosen, and the target is as it was.
bool Step(const Play::Lifecycle& state, Jump::Kind kind, int delta);
// The same from the nearest, whatever was heard before.
bool Nearest(const Play::Lifecycle& state, Jump::Kind kind);
void Reset() noexcept;
}
