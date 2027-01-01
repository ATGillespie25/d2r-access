// Items made for a test (situation_items.h), with a stand-in for the loader whose game thread runs when it is told to.
#include "game_session.h"
#include "situation_items.h"
#include "test_mode.h"
#include "test_support.h"

#include <windows.h>

#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;

namespace {
Play::Lifecycle g_game{.ready = true, .player = 1, .session = 5};
std::vector<std::function<void()>> g_queue;
std::vector<D2RL::Items::ItemCreateSpec> g_specs;
bool g_host = true;
D2RL::Items::Result g_result = D2RL::Items::Result::Success;
std::vector<D2RL::ItemHandle> g_removed;

D2RL::Inventory::Result __cdecl Player(const D2RL::PluginContext*, D2RL::PlayerHandle* player) noexcept { *player = 77; return D2RL::Inventory::Result::Success; }
D2RL::Threads::Result __cdecl OnGame(const D2RL::PluginContext* context, D2RL::Threads::Callback callback, void* data) noexcept {
	if (!g_host) return D2RL::Threads::Result::Unavailable;
	g_queue.push_back([=] { callback(context, data); });
	return D2RL::Threads::Result::Success;
}
D2RL::Items::Result __cdecl CreateItem(const D2RL::PluginContext*, D2RL::PlayerHandle player, const D2RL::Items::ItemCreateSpec* spec, D2RL::ItemHandle* item) noexcept {
	Check(player == 77, "it is made for the player");
	g_specs.push_back(*spec);
	*item = 9;
	return g_result;
}
D2RL::Items::Result __cdecl Info(const D2RL::PluginContext*, D2RL::ItemHandle, D2RL::Items::ItemInfo* info) noexcept {
	info->runtimeId = 31;
	info->container = D2RL::Items::ItemContainer::Inventory;
	info->x = 2;
	info->y = 0;
	info->quality = D2RL::Items::Quality::Rare;
	info->itemLevel = 30;
	return D2RL::Items::Result::Success;
}
D2RL::Inventory::Result __cdecl Each(const D2RL::PluginContext* context, D2RL::PlayerHandle player, const D2RL::Inventory::ItemFilter* filter, D2RL::Inventory::ItemCallback callback, void* data) noexcept {
	using D2RL::Items::ItemContainer;
	Check(player == 77 && filter->containerMask == D2RL::Items::ContainerBit(ItemContainer::Inventory), "only the player's bag is asked for");
	for (const auto& [handle, container] : {std::pair<D2RL::ItemHandle, ItemContainer>{11, ItemContainer::Inventory}, {12, ItemContainer::Equipment}, {13, ItemContainer::Inventory}}) {
		D2RL::Items::ItemInfo info{};
		info.structSize = sizeof(info);
		info.handle = handle;
		info.container = container;
		(void)callback(context, &info, data);
	}
	return D2RL::Inventory::Result::Success;
}
D2RL::Items::Result __cdecl Destroy(const D2RL::PluginContext*, D2RL::PlayerHandle, D2RL::ItemHandle item, D2RL::Items::SocketedItemPolicy) noexcept {
	g_removed.push_back(item);
	return g_result;
}
const D2RL::InventoryService inventory{.serviceSize = D2RL::InventoryServiceSize, .serviceVersion = D2RL::InventoryService::AbiVersion, .getLocalPlayer = Player,
	.forEachInventoryItem = Each};
const D2RL::ThreadService threads{D2RL::ThreadServiceSize, D2RL::ThreadService::AbiVersion, nullptr, OnGame};
const D2RL::ItemService items{.serviceSize = D2RL::ItemServiceSize, .serviceVersion = D2RL::ItemService::AbiVersion, .getItemInfo = Info, .createItem = CreateItem,
	.destroyItem = Destroy};
D2RL::ServiceQueryResult __cdecl Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** service) noexcept {
	*service = id == D2RL::ServiceId::Inventory ? static_cast<const void*>(&inventory) : id == D2RL::ServiceId::Thread ? static_cast<const void*>(&threads) : &items;
	return D2RL::ServiceQueryResult::Success;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .queryService = Query};
const D2RL::PluginContext context{.contextSize = D2RL::PluginContextSize, .api = &api, .activeMod = "d2ra-test"};
void RunGame() { for (auto& each : std::exchange(g_queue, {})) each(); }
}
namespace D2RAccess::GameSession { Play::Lifecycle Now() { return g_game; } }

int main() {
	const auto bow = *TestCommand::ParseItem("rare sbw bag"), cap = *TestCommand::ParseItem("unique cap bag");
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Check(SituationItems::Ask(&context, bow) && g_queue.empty(), "outside test mode nothing is asked of the loader");
	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();
	auto other = context;
	other.activeMod = "mine";
	Check(SituationItems::Ask(&other, bow) && g_queue.empty(), "nor with another mod");

	Check(!SituationItems::Ask(&context, bow) && !SituationItems::Take(), "it is made in a turn of the game, and until then there is no answer");
	RunGame();
	auto outcome = SituationItems::Take();
	Check(outcome && outcome->made && outcome->text == "id=31 container=4 at=2,0 quality=6 level=30", "then it is told as the loader has it");
	const auto& made = g_specs.at(0);
	Check(made.code == D2RL::Items::MakeItemCode("sbw") && made.quality == D2RL::Items::Quality::Rare && made.destination.container == D2RL::Items::ItemContainer::Inventory
		&& made.destination.placement == D2RL::Items::Placement::Automatic, "into the bag, wherever there is room");
	Check(made.flags == 0, "the loader refuses the flag for uniques with any other quality");
	Check(!SituationItems::Ask(&context, cap), "another");
	RunGame();
	Check(SituationItems::Take()->made && g_specs.at(1).flags == D2RL::Items::ItemCreateFlagBit(D2RL::Items::ItemCreateFlag::AllowDuplicateUnique), "a unique may be made twice");

	Check(!SituationItems::AskEmpty(&context) && g_removed.empty(), "the bag is emptied in a turn of the game too");
	RunGame();
	outcome = SituationItems::Take();
	Check(outcome && outcome->made && g_removed == std::vector<D2RL::ItemHandle>{11, 13}, "and nothing that is worn goes, even if the loader names it");
	Check(SituationItems::AskEmpty(&other) && g_queue.empty(), "never with another mod");

	g_result = D2RL::Items::Result::PolicyRejected;
	Check(!SituationItems::Ask(&context, bow), "one the loader won't make");
	RunGame();
	outcome = SituationItems::Take();
	Check(outcome && !outcome->made && outcome->text == "createItem answered 11", "its reason is told");
	g_host = false;
	Check(std::string(SituationItems::Ask(&context, bow)) == "the game does not run on this computer", "a guest makes nothing");
	g_host = true;

	Check(!SituationItems::Ask(&context, bow), "asked, and then nobody waits for it any more");
	SituationItems::Forget();
	const auto count = g_specs.size();
	RunGame();
	Check(g_specs.size() == count, "a late turn finds its request gone");
	Check(!SituationItems::Ask(&context, bow), "asked, and then the game ends");
	g_queue.clear();
	g_game.session = 6;
	outcome = SituationItems::Take();
	Check(outcome && !outcome->made, "nobody waits for a turn that never comes");
	Check(!SituationItems::Ask(&context, bow), "asked, and test mode is over before the turn");
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	RunGame();
	Check(g_specs.size() == count && !SituationItems::Take()->made, "the gate is asked again right before it acts");
	g_game.ready = false;
	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();
	Check(SituationItems::Ask(&context, bow) && g_queue.empty(), "in a menu there is nobody to make it for");
	Passed();
	return 0;
}
