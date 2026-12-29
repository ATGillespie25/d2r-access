#include "hand_notice.h"

#include "async_log.h"
#include "inventory_cursor.h"
#include "item_hand_reader.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <cstdio>
#include <string>

namespace D2RAccess::HandNotice {
namespace {
constexpr uint64_t HandCheckMs = 500; // GUESS: how often an item in hand is looked for
// GUESS: after the level's name and the difficulty news a new game opens with, which interrupt.
constexpr uint64_t HandFirstCheckMs = 4000;
uint64_t g_handCheckAt = 0;
bool g_handSaid = false;
uint64_t g_handSession = 0;

std::string Phrase(const D2RL::PluginContext* context) {
	const auto& strings = Strings::Current();
	const auto held = InventoryCursor::Held(context);
	const auto name = held && held->id ? ItemHandReader::ItemName(held->id, held->classId, held->quality) : std::string{};
	if (name.empty()) return strings.itemInHand;
	char text[300]{};
	std::snprintf(text, sizeof(text), strings.itemInHandWorld, name.c_str());
	return text;
}
}

bool Holding(const D2RL::PluginContext* context) { return InventoryCursor::HoldingItem(context).value_or(false); }

void Say(const D2RL::PluginContext* context, bool interrupt, const char* why) {
	AsyncLog::InfoF(context, "[keyboard] item in hand %s", why);
	const std::string text = Phrase(context);
	if (interrupt) ScreenReader::Speak(text, true);
	else ScreenReader::Tell(text, {"item in hand", {0}});
}

void Watch(const D2RL::PluginContext* context, uint64_t session, bool inPlay, uint64_t now) {
	if (session != g_handSession) { g_handSession = session; g_handSaid = false; g_handCheckAt = now + HandFirstCheckMs; }
	if (!inPlay || now < g_handCheckAt) return;
	g_handCheckAt = now + HandCheckMs;
	const bool holding = Holding(context);
	if (holding && !g_handSaid) Say(context, false, "in play");
	g_handSaid = holding;
}
}
