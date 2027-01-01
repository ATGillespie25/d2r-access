#include "own_drops_service.h"

#include "game_session.h"
#include "inventory_cursor.h"
#include "native_ground_items.h"
#include "own_drops.h"
#include "player_items.h"
#include "play_screen.h"

namespace D2RAccess::OwnDropsService {
namespace {
using Container = D2RL::Items::ItemContainer;
constexpr uint64_t LookMs = 200; // GUESS: quicker than anyone lets go of what they have just got
constexpr uint32_t Carried = D2RL::Items::ContainerBit(Container::Inventory) | D2RL::Items::ContainerBit(Container::Belt)
	| D2RL::Items::ContainerBit(Container::Equipment) | D2RL::Items::ContainerBit(Container::Cube)
	| D2RL::Items::ContainerBit(Container::PersonalStash) | D2RL::Items::ContainerBit(Container::SharedStash);

OwnDrops::Memory g_memory;
uint64_t g_session = 0, g_next = 0;
bool g_window = false;

void Enter(uint64_t session) {
	if (session == g_session) return;
	g_memory.Reset();
	g_session = session;
}
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	const auto state = GameSession::Now();
	if (!state.ready) return;
	Enter(state.session);
	const bool window = !PlayScreen::InPlay();
	if (now < g_next && window == g_window) return;
	g_next = now + LookMs;
	g_window = window;
	g_memory.Purse(NativeGroundItems::PlayerGold());
	g_memory.Carries(InventoryCursor::HeldItemId(context).value_or(0));
	// Only a window lets go of what is not in hand.
	if (!window) return;
	if (const auto items = PlayerItems::Read(context, Carried)) for (const auto& item : *items) g_memory.Carries(item.id);
}

void Seen(const std::vector<EntityModel::Entity>& ground) {
	Enter(GameSession::Now().session);
	g_memory.Purse(NativeGroundItems::PlayerGold());
	g_memory.Sees(ground);
}

bool Own(const EntityModel::Entity& thing) { return g_memory.Own(thing); }
bool Had(uint32_t item) { return g_memory.Had(item); }

void Reset() noexcept {
	g_memory.Reset();
	g_session = g_next = 0;
	g_window = false;
}
}
