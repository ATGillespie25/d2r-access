#include "free_probe.h"

#include "async_log.h"
#include "body_state.h"
#include "native_actions.h"
#include "native_free.h"

namespace D2RAccess::FreeProbe {
namespace {
const D2RL::PluginContext* g_context = nullptr;
Watch g_watch;
// As the difference began.
NativeFree::Answer g_game;
bool g_gate = false;
uint32_t g_mode = 0;
uint64_t g_sinceOrder = 0;
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	g_watch = {};
	(void)NativeFree::Initialize(context);
}

void Tick(bool gate, uint64_t now) {
	if (!NativeActions::Logging()) return;
	const auto game = NativeFree::Read();
	const bool ours = !gate && !BodyState::Busy(BodyState::Now().body);
	const auto line = g_watch.Look(game ? std::optional(game->free) : std::nullopt, ours, now);
	if (line)
		AsyncLog::InfoF(g_context, "[free] %s for %llu ms%s, from %llu ms after the last skill order: game acting=%d use_waits=%d slot_held=%d refuses=%d; ours gate=%d mode=%u",
			line->ours ? "we said free and the game not" : "the game said free and we not", static_cast<unsigned long long>(line->ms),
			line->over ? "" : " and still", static_cast<unsigned long long>(g_sinceOrder), g_game.acting ? 1 : 0, g_game.useWaits ? 1 : 0,
			g_game.slotHeld ? 1 : 0, g_game.refuses ? 1 : 0, g_gate ? 1 : 0, g_mode);
	if (!game || !g_watch.Began(now)) return;
	g_game = *game;
	g_gate = gate;
	g_mode = BodyState::Now().mode;
	const uint64_t order = NativeActions::Skills().at;
	g_sinceOrder = order ? now - order : 0;
}
}
