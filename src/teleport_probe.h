#pragma once

#include "play_lifecycle.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <sstream>
#include <string>

// Reads where a Teleport cast put the player: the console's probe casts (docs/teleport.md), and the
// player's own, whose staying put is said.
namespace D2RAccess::TeleportProbe {
void Register(const D2RL::PluginContext* context);
void Reset();
// The arguments after `access-actions teleport`; false when they make no sense. Any thread.
bool Queue(std::istringstream& words);
// A cast of the player's was sent. `still` is said when it did not move them; casts repeated from the
// same spot are judged together, by the first. UI thread.
void Cast(Radar::Position from, Radar::Position aim, std::string label, std::string still);
// Whether `still` was said since the last cast or the last call: a held key casts no more.
bool TakeStill();
void Tick(const Play::Lifecycle& state, uint64_t now);
}
