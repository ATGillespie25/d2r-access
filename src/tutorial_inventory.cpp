#include "tutorial_inventory.h"
#include "tutorial_player.h"
#include "tutorial_records.h"
#include "tutorial_start.h"
#include "tutorial_words.h"

#include "async_log.h"
#include "native_ground_items.h"
#include "panel_state.h"
#include "play_screen.h"

#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/item.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <set>
#include <string_view>
#include <vector>

namespace D2RAccess::TutorialService {
namespace {
// The inventory lesson (the user, 2026-10-21): walking the inventory and putting on what was picked
// up, and that an unidentified item cannot be worn, once the player picks up a weapon, armour, ring
// or amulet and it is calm. Kept as <key>#inventory=1.
constexpr std::string_view InventorySuffix = "#inventory";
constexpr std::string_view InventoryPanels[]{"PlayerInventoryExpansionLayout", "PlayerInventoryOriginalLayout"};
constexpr uint32_t WornTypes[]{D2RL::Items::MakeItemCode("weap"), D2RL::Items::MakeItemCode("armo"),
	D2RL::Items::MakeItemCode("ring"), D2RL::Items::MakeItemCode("amul")};

// The inventory lesson: waiting for something to wear; said; in the inventory; given.
enum class Kit { Waiting, Told, Open, Given };
Kit g_kit = Kit::Waiting;
std::set<uint32_t> g_knownItems; // the player's items when the lesson was armed and since
bool g_kitArmed = false, g_toldWorn = false;
uint32_t g_newItem = 0; // what was picked up to wear, 0 while nothing is

// One of the player's items, as the lesson needs it.
struct Held { uint32_t id = 0, classId = 0; D2RL::Items::ItemContainer container{}; bool identified = false; };
auto __cdecl CollectHeld(const D2RL::PluginContext*, const D2RL::Items::ItemInfo* info, void* userData) noexcept
	-> D2RL::Inventory::IterationAction {
	auto* items = static_cast<std::vector<Held>*>(userData);
	if (items && info && info->structSize >= D2RL::Items::ItemInfoRequiredSize)
		items->push_back({info->runtimeId, info->classId, info->container, (info->stateFlags & D2RL::Items::ItemStateIdentified) != 0});
	return D2RL::Inventory::IterationAction::Continue;
}
// The backpack and what is worn, through the loader's inventory service.
std::optional<std::vector<Held>> ReadHeld(const D2RL::PluginContext* context) {
	using D2RL::Items::ContainerBit;
	using D2RL::Items::ItemContainer;
	const D2RL::InventoryService* inventory = nullptr;
	if (!context || context->QueryService(&inventory) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)
		|| !inventory->getLocalPlayer || !inventory->forEachInventoryItem) return std::nullopt;
	D2RL::PlayerHandle player = D2RL::InvalidPlayerHandle;
	if (inventory->getLocalPlayer(context, &player) != D2RL::Inventory::Result::Success || player == D2RL::InvalidPlayerHandle)
		return std::nullopt;
	const D2RL::Inventory::ItemFilter filter{.structSize = static_cast<uint32_t>(sizeof(D2RL::Inventory::ItemFilter)), .flags = 0,
		.containerMask = ContainerBit(ItemContainer::Inventory) | ContainerBit(ItemContainer::Equipment), .reserved = 0};
	std::vector<Held> items;
	if (inventory->forEachInventoryItem(context, player, &filter, CollectHeld, &items) != D2RL::Inventory::Result::Success)
		return std::nullopt;
	return items;
}
bool Wearable(uint32_t classId) {
	return std::any_of(std::begin(WornTypes), std::end(WornTypes), [&](uint32_t type) { return NativeGroundItems::ClassIsType(classId, type); });
}
bool InventoryShown() {
	const auto& panels = PanelState::OpenPanels();
	return std::any_of(std::begin(InventoryPanels), std::end(InventoryPanels),
		[&](std::string_view panel) { return std::find(panels.begin(), panels.end(), panel) != panels.end(); });
}
}

void ResetKit() {
	g_kit = TutorialRecords::Given(Who().key, InventorySuffix) ? Kit::Given : Kit::Waiting;
	g_knownItems.clear();
	g_kitArmed = g_toldWorn = false;
	g_newItem = 0;
}

// Waiting, in play: something to wear the backpack did not hold before. Then it follows the player
// into the inventory, says when that item is worn, and is given back in play.
void WatchKit(const Poll& poll) {
	if (g_kit == Kit::Given) return;
	using D2RL::Items::ItemContainer;
	if (g_kit == Kit::Waiting) {
		if (g_newItem || !PlayScreen::InPlay()) return;
		const auto items = ReadHeld(poll.context);
		if (!items) return;
		for (const auto& item : *items) {
			const bool fresh = g_knownItems.insert(item.id).second;
			if (fresh && g_kitArmed && item.container == ItemContainer::Inventory && Wearable(item.classId)) g_newItem = item.id;
		}
		g_kitArmed = true;
		return;
	}
	if (InventoryShown()) {
		if (g_kit == Kit::Told) { g_kit = Kit::Open; MenuMessage(Render(Texts().kitOpen), InventoryShown); }
		if (g_toldWorn) return;
		const auto items = ReadHeld(poll.context);
		if (!items) return;
		const bool worn = std::any_of(items->begin(), items->end(),
			[](const Held& item) { return item.id == g_newItem && item.container == ItemContainer::Equipment; });
		if (worn) { g_toldWorn = true; MenuMessage(Render(Texts().kitWorn), InventoryShown); }
		return;
	}
	if (g_kit != Kit::Open || !PlayScreen::InPlay()) return;
	g_kit = Kit::Given;
	TutorialRecords::Give(Who().key, InventorySuffix);
	Message(Render(Texts().kitDone), AfterStepMs);
	if (poll.step != Tutorial::Step::Finished) Message(StepWords(poll.step), 0, false);
	AsyncLog::InfoF(poll.context, "[tutorial] inventory lesson given to %s", Who().name.c_str());
}

bool KitWaits() { return g_kit == Kit::Waiting && g_newItem; }
bool KitUnderWay() { return g_kit == Kit::Open; }

void TellKit(const D2RL::PluginContext* context) {
	g_kit = Kit::Told;
	Message(Render(Texts().kit), 0);
	AsyncLog::InfoF(context, "[tutorial] inventory lesson begins for %s (item %u)", Who().name.c_str(), g_newItem);
}
}
