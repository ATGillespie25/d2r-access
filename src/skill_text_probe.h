#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// Holds NativeSkillText against the tooltips the game draws, for the console and for test mode. It says nothing and
// writes to the log alone, and until it is asked it does nothing. docs/native-skill-text.md
namespace D2RAccess::SkillTextProbe {
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context, uint64_t now);
}
