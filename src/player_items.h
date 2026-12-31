#pragma once

#include <D2RLPlugin/item.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace D2RL { struct PluginContext; }

// The local player's items as they lie now. UI thread only.
namespace D2RAccess::PlayerItems {
struct Item { uint32_t id = 0; D2RL::Items::ItemContainer container{}; int x = 0, y = 0; uint32_t code = 0; };
// Those in the containers of `mask` (D2RL::Items::ContainerBit); nothing when unreadable.
std::optional<std::vector<Item>> Read(const D2RL::PluginContext* context, uint32_t mask);
}
