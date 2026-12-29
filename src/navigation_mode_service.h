#pragma once

#include <D2RLPlugin/api.h>

// The switch between exploration and full assistance (navigation_mode.h): [navigation] in the config, the
// settings list's `full-assistance`, and the console.
namespace D2RAccess::NavigationModeService {
void Register(const D2RL::PluginContext* context);
void Tick();
// Asks for the mode: the next Tick sets it and says it.
void Set(bool fullAssistance);
void Unregister();
}
