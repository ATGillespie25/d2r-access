#pragma once

#include <D2RLPlugin/api.h>

// What the host has: where it holds the player, the path it has for them, and the markers of its collision map that no
// unit stands on. Alone in the game, and as the host of others, the mod is in the host's process and can read it. For
// finding out why the game doesn't do as it is told, and for nothing else: test mode only, in lines that begin with
// "[host]" and come when something has changed. It changes one thing: it mends what the loader's skillTestCleanup leaves.
// A guest has no host to read, so no feature may use this.
// docs/collision-semantics.md#the-hosts-own-map
namespace D2RAccess::HostView {
// Always true: what can't be read is said in the log, and nothing depends on it.
bool Register(const D2RL::PluginContext* context);
// Writes down what came since the last update, and asks for the next turn. UI thread.
void Tick(const D2RL::PluginContext* context);
}
