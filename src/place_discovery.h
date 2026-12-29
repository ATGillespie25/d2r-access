#pragma once

#include <D2RLPlugin/api.h>

// News of fixed places as the scanner finds them, over the places the exploration store keeps.
// KnownPlaces, RememberPlaces and the rest of its readers are declared in terrain_service.h.
namespace D2RAccess::PlaceDiscovery {
// The log's context and the switch's configured start; nullptr at unload puts both back.
void Start(const D2RL::PluginContext* context);
// What was found and held back belongs to the game it was found in.
void NewGame();
}
