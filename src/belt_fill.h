#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// Alt+F in a menu: the game's filling of the belt (native_belt_fill.h), and its outcome in words. UI thread.
// docs/belt.md#filling-it
namespace D2RAccess::BeltFill {
// `belt` is the HUD's BeltWidget. The answer, or the wait for one, is said here. False when the game can't be asked.
bool Press(const D2RL::PluginContext* context, uintptr_t belt);
// Every update: says how many potions went in once the game shows it.
void Tick(const D2RL::PluginContext* context);
// An answer is still to be told.
bool Owes();
void Reset();
}
