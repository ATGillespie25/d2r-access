#pragma once

#include <D2RLPlugin/api.h>

// Measurements a local build logs while the game is played, each only when it changes: whether the loader's idea of
// the focused widget follows the game's, what the loader's widget calls cost, and how far apart a tooltip is drawn.
// A release does nothing here. UI thread.
namespace D2RAccess::FocusProbe {
void Tick(const D2RL::PluginContext* context);
}
