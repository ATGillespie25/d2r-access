#pragma once

#include "entity_model.h"

#include <cstdint>
#include <vector>

namespace D2RL { struct PluginContext; }

// Keeps OwnDrops::Memory: what the player carries, while a window or their hand could let go of it. UI thread only.
namespace D2RAccess::OwnDropsService {
void Tick(const D2RL::PluginContext* context, uint64_t now);
// The items on the ground, as just read.
void Seen(const std::vector<EntityModel::Entity>& ground);
// Whether the player dropped it, as of the last Seen.
bool Own(const EntityModel::Entity& thing);
// Whether the player has had this item, by what was last read of their bag.
bool Had(uint32_t item);
void Reset() noexcept;
}
