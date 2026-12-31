#pragma once

#include <D2RLPlugin/api.h>

// What the server makes of each command of the player, for measuring it: in test mode one line in the log for each, with
// its number, size, result and flags, and never its bytes. The loader tells of them (network.h, "Client command
// observers"), and only on the computer the game runs on. Of the server's own messages only the heartbeat is watched.
// Without test mode nothing is registered. docs/answer-times.md
namespace D2RAccess::CommandLog {
// Always true: a loader that can't tell is said in the log, and nothing depends on it.
bool Register(const D2RL::PluginContext* context);
// Writes down what came since the last update. UI thread.
void Tick(const D2RL::PluginContext* context);
void Unregister();
}
