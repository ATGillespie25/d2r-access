#pragma once

#include <D2RLPlugin/api.h>

// The way to the current target, said once on request: its length and its legs, over the ground a walk there
// would take. Ctrl+E, and BACK + right stick down. It moves nothing. UI thread only. docs/route-description.md
namespace D2RAccess::RouteDescription {
void Register(const D2RL::PluginContext* context);
// Takes the pad's BACK chords with LB, A and the right stick up and down, whether or not something answers them.
void Tick(const D2RL::PluginContext* context);
void Unregister();
}
