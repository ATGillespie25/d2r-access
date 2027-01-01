#include "situation_items.h"

#include "game_session.h"
#include "situation_gate.h"

#include <cstdint>
#include <cstdio>
#include <mutex>
#include <vector>

namespace D2RAccess::SituationItems {
namespace {
using namespace D2RL::Items;

// The same each time, so that the same item comes of the same request.
constexpr uint32_t GenerationSeed = 0x1234567, ItemSeed = 0x7654321;
// Policy: as high as any quality needs, and the item says itself what it requires.
constexpr uint32_t ItemLevel = 30;

struct Request {
	uint64_t number = 0; // 0 for none
	uint64_t session = 0;
	D2RL::PlayerHandle player = D2RL::InvalidPlayerHandle;
	TestCommand::Item item;
	bool empties = false; // the bag, instead of making `item`
	std::optional<Outcome> outcome;
};
std::mutex g_mutex; // the game's thread answers
Request g_request;
uint64_t g_last = 0;

Quality QualityOf(TestCommand::Item::Quality quality) {
	using Asked = TestCommand::Item::Quality;
	return quality == Asked::Magic ? Quality::Magic : quality == Asked::Rare ? Quality::Rare : quality == Asked::Unique ? Quality::Unique : Quality::Normal;
}

ItemCreateSpec SpecOf(const TestCommand::Item& item) {
	ItemCreateSpec spec{};
	spec.structSize = sizeof(spec);
	spec.quality = QualityOf(item.quality);
	// With any other quality the loader answers that the request is wrong (docs/engine-facts.md#the-loaders-cheats).
	if (spec.quality == Quality::Unique) spec.flags = ItemCreateFlagBit(ItemCreateFlag::AllowDuplicateUnique);
	spec.code = MakeItemCode(item.code[0], item.code[1], item.code[2], item.code[3]);
	spec.qualityRecordId = RandomQualityRecord;
	spec.itemLevel = ItemLevel;
	spec.seedMode = SeedMode::Deterministic;
	spec.generationSeed = GenerationSeed;
	spec.itemSeed = ItemSeed;
	spec.quantity = DefaultValue;
	spec.durability = DefaultValue;
	spec.stateFlags = item.identified ? ItemStateIdentified : 0;
	spec.destination.structSize = sizeof(spec.destination);
	spec.destination.container = ItemContainer::Inventory;
	spec.destination.placement = Placement::Automatic;
	return spec;
}

auto __cdecl Collect(const D2RL::PluginContext*, const ItemInfo* info, void* handles) noexcept -> D2RL::Inventory::IterationAction {
	try {
		if (info && info->structSize >= ItemInfoRequiredSize && info->container == ItemContainer::Inventory)
			static_cast<std::vector<D2RL::ItemHandle>*>(handles)->push_back(info->handle);
		return D2RL::Inventory::IterationAction::Continue;
	} catch (...) { return D2RL::Inventory::IterationAction::Stop; }
}

Outcome Empty(const D2RL::PluginContext* context, const D2RL::ItemService& items, D2RL::PlayerHandle player) {
	const D2RL::InventoryService* inventory = nullptr;
	if (context->QueryService(&inventory) != D2RL::ServiceQueryResult::Success || !D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)
		|| !inventory->forEachInventoryItem || !items.destroyItem) return {false, "the loader can't remove items"};
	const D2RL::Inventory::ItemFilter filter{.structSize = sizeof(filter), .flags = 0, .containerMask = ContainerBit(ItemContainer::Inventory), .reserved = 0};
	std::vector<D2RL::ItemHandle> handles;
	if (const auto result = inventory->forEachInventoryItem(context, player, &filter, Collect, &handles); result != D2RL::Inventory::Result::Success)
		return {false, "the bag can't be read"};
	for (const auto handle : handles) if (const auto result = items.destroyItem(context, player, handle, SocketedItemPolicy::DestroyContents); result != Result::Success)
		return {false, "destroyItem answered " + std::to_string(static_cast<unsigned>(result))};
	return {true, std::to_string(handles.size()) + " items removed"};
}

Outcome Make(const D2RL::PluginContext* context, const Request& request) {
	const D2RL::ItemService* items = nullptr;
	if (const char* why = SituationGate::Refusal(context)) return {false, why};
	if (context->QueryService(&items) != D2RL::ServiceQueryResult::Success || !D2RL::HasItemServiceField(items, D2RL::ItemServiceRequiredSize)
		|| !items->createItem || !items->getItemInfo) return {false, "the loader has no item service"};
	if (request.empties) return Empty(context, *items, request.player);
	D2RL::ItemHandle handle{};
	char text[160]{};
	const auto spec = SpecOf(request.item);
	if (const auto result = items->createItem(context, request.player, &spec, &handle); result != Result::Success) {
		std::snprintf(text, sizeof(text), "createItem answered %u", static_cast<unsigned>(result));
		return {false, text};
	}
	ItemInfo info{};
	info.structSize = sizeof(info);
	if (const auto result = items->getItemInfo(context, handle, &info); result != Result::Success) {
		std::snprintf(text, sizeof(text), "but getItemInfo answered %u", static_cast<unsigned>(result));
		return {true, text};
	}
	std::snprintf(text, sizeof(text), "id=%u container=%u at=%d,%d quality=%u level=%u", info.runtimeId, static_cast<unsigned>(info.container), info.x, info.y,
		static_cast<unsigned>(info.quality), info.itemLevel);
	return {true, text};
}

void __cdecl OnGameThread(const D2RL::PluginContext* context, void* number) noexcept {
	const auto mine = reinterpret_cast<uint64_t>(number);
	try {
		Request request;
		{
			std::lock_guard lock(g_mutex);
			if (g_request.number != mine) return;
			request = g_request;
		}
		auto outcome = Make(context, request);
		std::lock_guard lock(g_mutex);
		if (g_request.number == mine) g_request.outcome = std::move(outcome);
	} catch (...) { // out of memory: an answer without words needs none
		std::lock_guard lock(g_mutex);
		if (g_request.number == mine) g_request.outcome.emplace();
	}
}

const char* Send(const D2RL::PluginContext* context, Request request) {
	if (const char* why = SituationGate::Refusal(context)) return why;
	const auto now = GameSession::Now();
	if (!now.ready) return "no game is being played";
	const D2RL::InventoryService* inventory = nullptr;
	const D2RL::ThreadService* threads = nullptr;
	if (context->QueryService(&inventory) != D2RL::ServiceQueryResult::Success || !D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)
		|| !inventory->getLocalPlayer || context->QueryService(&threads) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasThreadServiceField(threads, D2RL::ThreadServiceRequiredSize)) return "the loader lacks a service for it";
	request.number = ++g_last;
	request.session = now.session;
	if (inventory->getLocalPlayer(context, &request.player) != D2RL::Inventory::Result::Success || request.player == D2RL::InvalidPlayerHandle)
		return "the loader does not know the player";
	{
		std::lock_guard lock(g_mutex);
		g_request = request;
	}
	if (threads->runOnGameThread(context, OnGameThread, reinterpret_cast<void*>(request.number)) == D2RL::Threads::Result::Success) return nullptr;
	Forget();
	return "the game does not run on this computer";
}
}

const char* Ask(const D2RL::PluginContext* context, const TestCommand::Item& item) { return Send(context, {.item = item}); }
const char* AskEmpty(const D2RL::PluginContext* context) { return Send(context, {.empties = true}); }

std::optional<Outcome> Take() {
	std::lock_guard lock(g_mutex);
	auto outcome = std::move(g_request.outcome);
	if (!outcome && GameSession::Now().session != g_request.session) outcome = Outcome{false, "the game ended before it was made"};
	if (outcome) g_request = {};
	return outcome;
}

void Forget() {
	std::lock_guard lock(g_mutex);
	g_request = {};
}
}
