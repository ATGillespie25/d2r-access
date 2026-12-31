#include "player_items.h"

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/inventory.h>

namespace D2RAccess::PlayerItems {
namespace {
auto __cdecl Collect(const D2RL::PluginContext*, const D2RL::Items::ItemInfo* info, void* userData) noexcept -> D2RL::Inventory::IterationAction {
	auto* items = static_cast<std::vector<Item>*>(userData);
	if (items && info && info->structSize >= D2RL::Items::ItemInfoRequiredSize) items->push_back({info->runtimeId, info->container, info->x, info->y, info->code});
	return D2RL::Inventory::IterationAction::Continue;
}
}

std::optional<std::vector<Item>> Read(const D2RL::PluginContext* context, uint32_t mask) {
	const D2RL::InventoryService* inventory = nullptr;
	if (!context || context->QueryService(&inventory) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)
		|| !inventory->getLocalPlayer || !inventory->forEachInventoryItem) return std::nullopt;
	D2RL::PlayerHandle player = D2RL::InvalidPlayerHandle;
	if (inventory->getLocalPlayer(context, &player) != D2RL::Inventory::Result::Success || player == D2RL::InvalidPlayerHandle) return std::nullopt;
	const D2RL::Inventory::ItemFilter filter{.structSize = static_cast<uint32_t>(sizeof(D2RL::Inventory::ItemFilter)), .flags = 0,
		.containerMask = mask, .reserved = 0};
	std::vector<Item> items;
	if (inventory->forEachInventoryItem(context, player, &filter, Collect, &items) != D2RL::Inventory::Result::Success) return std::nullopt;
	return items;
}
}
