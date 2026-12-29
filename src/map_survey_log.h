#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <vector>

// What the scanner's reads found, for the log alone: nothing here changes what is listed.
namespace D2RAccess::MapSurveyService {
// What the act has built around this level, once per level. The exits
// category is fed from this: a town has no warp of its own, so the only way
// out it can offer is the area next door. If a neighbour is missing from the
// list there is nothing to point at, and this line says which of the two
// happened rather than leaving an empty category to be guessed about.
void LogAreas(const D2RL::PluginContext* context, const Play::Lifecycle& state);
// The town NPCs listed from afar and how many of them were seen, whenever either number changes: whether every
// NPC of the town has a spawn point the reader finds (docs/entity-scan.md).
void LogTownNpcs(const D2RL::PluginContext* context, const Play::Lifecycle& state, const std::vector<EntityModel::Entity>& townNpcs, size_t seen);
}
