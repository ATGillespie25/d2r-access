#include "hop_watch.h"

#include "act_outcome.h"
#include "async_log.h"
#include "native_world.h"
#include "play_reach.h"
#include "teleport_aim.h"

#include <windows.h>
#include <utility>

namespace D2RAccess::HopWatch {
namespace {
using Play::Distance;
using Play::Lifecycle;
using CollisionWorld::Position;

const D2RL::PluginContext* g_context = nullptr;
struct Sent { bool active = false; uint64_t at = 0; Position from{}, aim{}; std::string label; };
Sent g_sent;
}

void Tick(const Lifecycle& state, uint64_t now) {
	if (!g_sent.active || now - g_sent.at < ActOutcome::TeleportSettleMs) return;
	g_sent.active = false;
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) {
		AsyncLog::Info(g_context, "[teleport] landing: the world could not be read");
		return;
	}
	const double moved = Distance(world.player, g_sent.from), asked = Distance(g_sent.aim, g_sent.from);
	const double off = Distance(world.player, g_sent.aim);
	// Where the landing lies along the line asked for, and how far beside it.
	const double ux = asked > 0 ? (g_sent.aim.x - g_sent.from.x) / asked : 0, uy = asked > 0 ? (g_sent.aim.y - g_sent.from.y) / asked : 0;
	const double along = (world.player.x - g_sent.from.x) * ux + (world.player.y - g_sent.from.y) * uy;
	const double beside = (world.player.x - g_sent.from.x) * -uy + (world.player.y - g_sent.from.y) * ux;
	AsyncLog::InfoF(g_context, "[teleport] %s: landed %.0f,%.0f; moved %.1f of %.1f asked; along %.1f, beside %.1f, %.1f from the aim; level %d",
		g_sent.label.c_str(), world.player.x, world.player.y, moved, asked, along, beside, off, state.level);
}

void Cast(Position from, Position aim, std::string label) {
	const bool again = g_sent.active && Distance(from, g_sent.from) < TeleportAim::MinHop;
	const uint64_t at = again ? g_sent.at : GetTickCount64();
	g_sent = {true, at, from, aim, std::move(label)};
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
void Reset() {
	g_context = nullptr;
	g_sent = {};
}
}
