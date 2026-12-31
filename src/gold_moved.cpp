#include "gold_moved.h"

#include "async_log.h"
#include "gold_part.h"
#include "inventory_arrival_service.h"
#include "native_ground_items.h"
#include "panel_state.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <string_view>

namespace D2RAccess::GoldMoved {
namespace {
constexpr std::string_view StashPrefix = "Bank", TradePanel = "TradeLayout"; // BankExpansionLayout and BankOriginalLayout
Wait g_wait;
std::string g_typed;  // the amount in the box
bool g_drops = false; // onto the ground, and not into a stash or a trade
}

void Confirmed() {
	g_typed = GoldPart::Typed();
	g_drops = std::ranges::none_of(PanelState::OpenPanels(), [](std::string_view name) { return name.starts_with(StashPrefix) || name == TradePanel; });
	g_wait.Confirmed(NativeGroundItems::PlayerGold(), g_typed.find_first_of("123456789") != std::string::npos, GetTickCount64());
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_wait.Owes()) return;
	const auto moved = g_wait.Update(NativeGroundItems::PlayerGold(), GetTickCount64());
	if (g_wait.Owes()) return;
	AsyncLog::InfoF(context, "[gold] confirmed: %s by %d%s", moved ? "what is carried changed" : "nothing changed", moved.value_or(0), g_drops ? ", to the ground" : "");
	if (!moved) { // in a stash or a trade the reader of that says what there is
		if (g_drops) ScreenReader::Urge(Phrase::Formatted(Strings::Current().outcomeRefused, Phrase::Formatted(Strings::Current().goldCarried, g_typed)));
		return;
	}
	if (!g_drops) return InventoryArrivalService::TellGold(context);
	if (*moved > 0) return;
	const auto& strings = Strings::Current();
	ScreenReader::Urge(Phrase::Formatted(strings.itemDropped, Phrase::Formatted(strings.goldCarried, std::to_string(-*moved))));
}

bool Owes() { return g_wait.Owes(); }
}
