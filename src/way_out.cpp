#include "way_out.h"

#include "act_watch.h"
#include "async_log.h"
#include "current_target.h"
#include "kept_press.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "warp_guard.h"

#include <atomic>
#include <string>

namespace D2RAccess::WayOut {
namespace {
using KeptPress::Step;

constexpr uint64_t LookMs = 500; // Policy: how often the way out kept is looked for

const D2RL::PluginContext* g_context = nullptr;
std::atomic<uint64_t> g_usedMs{0};
KeptPress::Kept g_kept;
CurrentTarget::Tracked g_target; // what the press was for, whatever is chosen meanwhile
uint64_t g_nextLook = 0;

std::string Name() { return Play::NameOf(g_target.entity); }
// Unasked by now, and often beside a new area's name: it waits its turn.
void SayGone(const char* why) {
	AsyncLog::InfoF(g_context, "[way-out] %s: not taken, %s", g_target.entity.name.c_str(), why);
	ScreenReader::Tell(Play::Format(Strings::Current().targetGone, Name().c_str()), {"outcome"});
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
void Reset() noexcept { g_kept.Drop(); }

void Used(uint64_t now) { g_usedMs = now; }
void Forget() { g_usedMs = 0; }

bool Busy(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now) {
	return CurrentTarget::Warps(target) && WarpGuard::Busy(now, g_usedMs.load(), state.levelChangedMs);
}

void Keep(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now) {
	if (ActWatch::Owes(target)) {
		AsyncLog::InfoF(g_context, "[way-out] %s: already being taken, one answer serves both presses", target.name.c_str());
		return;
	}
	Drop("replaced");
	g_target = {};
	g_target.entity = target;
	g_kept.Start(state.session, state.level);
	g_nextLook = now + LookMs;
	AsyncLog::InfoF(g_context, "[way-out] %s: kept for %llu ms, a change of area settles", target.name.c_str(),
		static_cast<unsigned long long>(WarpGuard::Left(now, g_usedMs.load(), state.levelChangedMs)));
	ScreenReader::Speak(Play::Format(Strings::Current().outcomeWaiting, Name().c_str()), true);
}

bool Waits() { return g_kept.Active(); }

void Drop(const char* reason) {
	if (g_kept.Active()) ScreenReader::Withhold(Name(), "outcome", reason);
	g_kept.Drop();
}

std::optional<EntityRadar::Entity> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now) {
	if (!g_kept.Active()) return std::nullopt;
	if (inPlay && now >= g_nextLook) {
		g_nextLook = now + LookMs;
		if (Play::Scene scene; Play::Look(state, scene, true, true))
			CurrentTarget::Observe(g_target, Play::ReadingOf(state, scene, &g_target.entity, false));
	}
	switch (g_kept.Tick({.session = state.ready ? state.session : 0, .level = state.level, .inPlay = inPlay,
		.busy = Busy(state, g_target.entity, now), .lost = g_target.loss != CurrentTarget::Loss::None})) {
	case Step::Wait:     break;
	case Step::Go:
		AsyncLog::InfoF(g_context, "[way-out] %s: the wait is over", g_target.entity.name.c_str());
		return g_target.entity;
	case Step::Gone:     SayGone("it is gone"); break;
	case Step::Left:     SayGone("the player is in another area"); break;
	case Step::TookOver: ScreenReader::Withhold(Name(), "outcome", "player took over"); break;
	case Step::NoGame:   ScreenReader::Withhold(Name(), "outcome", "game left"); break;
	}
	return std::nullopt;
}
}
