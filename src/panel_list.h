#pragma once

#include <D2RLPlugin/api.h>

#include <string>
#include <vector>

// The panels the game shows, read from its own list at the start of each update and given to PanelState, which holds
// them against the messages. UI thread; before every reader, so that all of an update see the same panels.
namespace D2RAccess::PanelList {
void Tick(const D2RL::PluginContext* context);
// Their names as last read; empty when the list cannot be read.
const std::vector<std::string>& Shown();
}
