#pragma once

#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// The game's own left click on the world, called one layer below its mouse handler: the function that takes a new
// click, a held one and a let go one, with a cell in place of the pointer. What is clicked on is what the game takes
// the pointer to be on (NativeHover::Hold). UI thread only. docs/native-click-trial.md
namespace D2RAccess::NativeClick {
bool Initialize(const D2RL::PluginContext* context);
// False when a fingerprint did not match, or a call faulted.
bool Available();

// The button goes down at `cell`. `standStill` is Shift held, `run` the player's gait. Whether the game took it: not
// with a panel open, nor when it has had a click in this frame already. Nothing when it cannot be called.
// It stands for a mouse button that is never seen down, so the game does not go on with it by itself.
std::optional<bool> Press(Radar::Position cell, bool standStill, bool run) noexcept;
// It comes up again. In a later frame than the press, else the game does not take it.
std::optional<bool> Release(Radar::Position cell, bool run) noexcept;

// What the game will use, or strike, once the character has walked up to it.
struct Pending { uint32_t command = 0, type = 0, id = 0; };
std::optional<Pending> Awaited() noexcept;
// Forgets that. While it waits the game takes no order to walk, so this goes before any of ours.
void Forget() noexcept;
}
