#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// Says that an item is still in the player's hand, which keeps the game from taking a click on the world.
namespace D2RAccess::HandNotice {
// Every update: said once in play for each time the hand fills.
void Watch(const D2RL::PluginContext* context, uint64_t session, bool inPlay, uint64_t now);
bool Holding(const D2RL::PluginContext* context);
void Say(const D2RL::PluginContext* context, bool interrupt, const char* why);
}
