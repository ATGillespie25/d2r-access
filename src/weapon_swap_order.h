#pragma once

#include <D2RLPlugin/api.h>

// The key that swaps the weapons: it gives the order by the game's own handler (native_swap.h) and says when the game
// refuses it. The weapons then in hand are named by weapon_swap_service.h, also when they come late, after a refusal.
// UI thread. docs/weapon-swap.md#refused
namespace D2RAccess::WeaponSwapOrder {
// The key was pressed. After Tick in an update, as the game has not seen the order before the next.
void Give(const D2RL::PluginContext* context);
// Once in each update.
void Tick(const D2RL::PluginContext* context);
// A swap was asked for, and neither the other set nor "Refused" has come of it.
bool Owes();
void Reset();
}
