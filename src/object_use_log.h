#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// One line in the log for each use of an object (a chest, a bed, a lever), written as the use is sent: where the
// character stood and what the game's own two tests for a click on an object said. The first is its reach, the second a
// line from the character to the object that nothing bars. A use that fails either is refused.
namespace D2RAccess::ObjectUseLog {
// On a mismatch the line leaves out the two tests and says so.
void Initialize(const D2RL::PluginContext* context);
// UI thread, and before the use is sent. Changes nothing.
void Note(uintptr_t player, uint32_t object) noexcept;
}
