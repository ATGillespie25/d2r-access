#pragma once

#include "entity_radar.h"
#include "play_lifecycle.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// A trial, off unless Ctrl+G or `access-actions click on`: F gives the game a click on its target, and the game walks up,
// uses or strikes, and refuses. click_watch.h decides; this is its hands in the game. UI thread only, unless said.
// docs/native-click-trial.md
namespace D2RAccess::ClickService {
void Register(const D2RL::PluginContext* context);
// Any thread. False when the game's click cannot be called.
bool SetEnabled(bool on);
bool Enabled();
// Our own wait before a second way out (warp_guard.h), for clicks alone. On at every start, and whenever the click
// is switched. Off is for the last step of the trial, and may close the game. False, and nothing done, with the click off.
bool SetLockout(bool on);
bool Lockout();

// Gives the game a click on `target`. False when it is for the mod's own way, and why is logged.
// `named`: the player has just heard its name.
bool Take(const Play::Lifecycle& state, Radar::Position player, const EntityRadar::Entity& target, bool inPlace, bool named, uint64_t now);

// What a click got nowhere with, for the mod's own way to go on with.
struct Left { EntityRadar::Entity target; bool inPlace = false; };
// Every update, before anything else gives the character an order.
std::optional<Left> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now);

// Something else takes the character: the game forgets what it was on its way to.
void Abandon() noexcept;
void Reset() noexcept;
}
