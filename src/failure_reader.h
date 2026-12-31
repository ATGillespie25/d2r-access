#pragma once

#include <string_view>

namespace D2RL { struct PluginContext; }

// Says why a game was not joined, or was lost. The game remakes the panel in every frame, and at an update it stands
// emptied (MEASURED 2026-12-30), so it is read as the first message of a frame comes, before that. UI thread.
namespace D2RAccess::FailureReader {
// Every message of the game's, before it is acted on.
void Note(const D2RL::PluginContext* context, std::string_view target, std::string_view command, std::string_view text);
void Tick(const D2RL::PluginContext* context);
// The failure on screen is still to be told.
bool Owes();
}
