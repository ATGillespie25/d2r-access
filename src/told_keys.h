#pragma once

#include <D2RLPlugin/api.h>

// What the game is told when it asks Windows which keys are down, in test mode alone: the keys a test holds, and the
// real ones only while the player has come to the game's window. So a test's Shift is held for its own game and for
// nobody else: nothing is sent to Windows, and it is gone with the game. docs/background/driving.md#keys-that-are-held
namespace D2RAccess::ToldKeys {
// Puts ours in the place of the game's pointers to Windows' functions. Outside test mode it does nothing.
void Start(const D2RL::PluginContext* context);
// Whether the game asks us. Without that a click with Shift would be one without.
bool Works();
void Stop();
}
