#pragma once

#include "play_lifecycle.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <sstream>
#include <string>

// Logs where a Teleport cast put the player: the console's probe casts (docs/teleport.md) and the player's own. What the
// player hears of those is ActWatch's.
namespace D2RAccess::TeleportProbe {
void Register(const D2RL::PluginContext* context);
void Reset();
// The arguments after `access-actions teleport`; false when they make no sense. Any thread.
bool Queue(std::istringstream& words);
// A cast of the player's was sent. Those repeated from the same spot have one line, in the first one's time. UI thread.
void Cast(Radar::Position from, Radar::Position aim, std::string label);
void Tick(const Play::Lifecycle& state, uint64_t now);
}
