#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <filesystem>

// The list's switches kept between sessions (settings_store.h).
namespace D2RAccess::SettingsPersist {
void SetFile(std::filesystem::path file);
// Every update: loads once, puts the saved switches back one at a time, then saves what changes. UI thread.
void Tick(const D2RL::PluginContext* context, uint64_t now);
// Saved switches are still being put back.
bool Owes();
}
