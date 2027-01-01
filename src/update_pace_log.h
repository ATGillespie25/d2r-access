#pragma once

#include <cstdint>

namespace D2RL { struct PluginContext; }

// Writes in the log how fast the game's updates come: as it starts, in each new area and when that changes (update_pace.h).
namespace D2RAccess::UpdatePaceLog {
void Tick(const D2RL::PluginContext* context, uint64_t now);
}
