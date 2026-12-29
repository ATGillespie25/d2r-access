#include "pad_watch.h"

#include "act_outcome.h"
#include "act_watch.h"
#include "async_log.h"
#include "level_memory.h"
#include "level_route.h"
#include "native_actions.h"
#include "play_reach.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <cstdio>
#include <optional>

namespace D2RAccess::PadWatch {
namespace {
using Play::Distance;
using Play::Lifecycle;
using Radar::Position;

const D2RL::PluginContext* g_context = nullptr;

// Where the pad put the player against where it was worked out to lead is the measure of that working out.
// 2026-10-02 a pad sent the player 0.25 to 0.6 s after the key, and the pads of a pair stood 6 cells apart
// at the least, across a void.
constexpr uint64_t SentGapMs = 250; // two reads no farther apart than this...
constexpr double SentFar = 4;       // ...and farther apart than this are a pad's jump: running covers 1.4 cells in 0.1 s
struct Use { bool active = false; uint64_t session = 0, since = 0, lastAt = 0; int level = 0; LevelRoute::Pad pad; Position last; };
Use g_use;
}

void Start(const Lifecycle& state, const EntityRadar::Entity& pad, Position player, uint64_t now) {
	g_use = {true, state.session, now, now, state.level, LevelMemory::PadOf(pad), player};
}

void Tick(const Lifecycle& state, uint64_t now) {
	if (!g_use.active) return;
	const auto& pad = g_use.pad;
	if (state.session != g_use.session || state.level != g_use.level || now - g_use.since > ActOutcome::PadJumpMs) {
		g_use.active = false;
		AsyncLog::InfoF(g_context, "[keyboard] pad at %d,%d class %u used, and no teleport seen", pad.x, pad.y, pad.padClass);
		return;
	}
	const auto move = NativeActions::ReadMoveState();
	if (!move.read) return;
	const Position at = NativeActions::PlaceOf(move);
	const bool jumped = now - g_use.lastAt <= SentGapMs && Distance(at, g_use.last) > SentFar;
	g_use.last = at;
	g_use.lastAt = now;
	if (!jumped) return;
	g_use.active = false;
	ActWatch::Jumped();
	ScreenReader::Speak(Strings::Current().teleported, true);
	auto* pads = LevelMemory::PadsOf(state);
	const auto* graph = LevelMemory::Rooms(state);
	std::optional<LevelRoute::Link> expected;
	LevelRoute::Pad to;
	bool beside = false;
	if (pads) {
		if (graph) expected = pads->Lead(pad, graph->rooms);
		beside = pads->Used(pad, at, to);
	}
	char landed[64] = "beside no pad known", lead[96] = "nowhere known";
	if (beside) std::snprintf(landed, sizeof landed, "beside the pad at %d,%d", to.x, to.y);
	if (expected) std::snprintf(lead, sizeof lead, "the pad at %d,%d, %s", expected->to.x, expected->to.y, expected->seen ? "seen before" : "by the rule");
	AsyncLog::InfoF(g_context, "[keyboard] teleported: pad at %d,%d class %u, landed %.0f,%.0f %s; expected %s: %s",
		pad.x, pad.y, pad.padClass, at.x, at.y, landed, lead,
		!expected || !beside ? "nothing to compare" : expected->to == to ? "as expected" : "NOT as expected");
}

void Cancel() noexcept { g_use.active = false; }
void Register(const D2RL::PluginContext* context) { g_context = context; }
}
