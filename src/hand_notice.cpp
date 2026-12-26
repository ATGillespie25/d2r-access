#include "hand_notice.h"

#include "async_log.h"
#include "inventory_cursor.h"
#include "screen_reader.h"
#include "speech_strings.h"

namespace D2RAccess::HandNotice {
namespace {
constexpr uint64_t HandCheckMs = 500;
// After the level's name and the difficulty news a new game opens with, which interrupt.
constexpr uint64_t HandFirstCheckMs = 4000;
uint64_t g_handCheckAt = 0;
bool g_handSaid = false;
uint64_t g_handSession = 0;
}

bool Holding(const D2RL::PluginContext* context) { return InventoryCursor::HoldingItem(context).value_or(false); }

void Say(const D2RL::PluginContext* context, bool interrupt, const char* why) {
	AsyncLog::InfoF(context, "[keyboard] item in hand %s", why);
	if (interrupt) ScreenReader::Speak(Strings::Current().itemInHandWorld, true);
	else ScreenReader::Tell(Strings::Current().itemInHandWorld, {"item in hand", {0}});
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
