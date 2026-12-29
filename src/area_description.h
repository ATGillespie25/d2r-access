#pragma once

#include <D2RLPlugin/api.h>

// The hand-written words of the area the player is in (descriptions.h), on request, and the area told to the
// descriptions whenever it changes.
namespace D2RAccess::AreaDescription {
void Tick(const D2RL::PluginContext* context);
// BACK + right stick up, Shift+Y (a tester, 2026-10-16).
void Speak(const D2RL::PluginContext* context, int level);
void Reset();
}
