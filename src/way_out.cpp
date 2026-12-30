#include "way_out.h"

#include "act_watch.h"
#include "async_log.h"
#include "current_target.h"
#include "keyboard_service.h"
#include "native_actions.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "warp_guard.h"

#include <atomic>
#include <string>

namespace D2RAccess::WayOut {
namespace {
using Step = WaitingOrder::Step;

constexpr uint64_t LookMs = 500; // GUESS: how often the way out waited for is looked for

const D2RL::PluginContext* g_context = nullptr;
std::atomic<uint64_t> g_usedMs{0};
CurrentTarget::Tracked g_target; // what the use that waits is of, whatever is chosen meanwhile
uint64_t g_nextLook = 0;

WarpGuard::Way WayOf(const EntityModel::Entity& target) {
	if (target.category == EntityModel::Category::Portal) return WarpGuard::Way::Portal;
	return target.unit == static_cast<uint8_t>(NativeActions::Unit::Tile) ? WarpGuard::Way::Stairs : WarpGuard::Way::Unknown;
}

std::string Name() { return Play::NameOf(g_target.entity); }
// Unasked by now, and often beside a new area's name: it waits its turn.
void SayGone(const char* why) {
	AsyncLog::InfoF(g_context, "[way-out] %s: not taken, %s", g_target.entity.name.c_str(), why);
	ScreenReader::Outcome(Play::Format(Strings::Current().targetGone, Name().c_str()), g_target.entity.id);
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Used(uint64_t now) { g_usedMs = now; }
void Forget() { g_usedMs = 0; }

bool Busy(const Play::Lifecycle& state, const EntityModel::Entity& target, uint64_t now) {
	return CurrentTarget::Warps(target) && WarpGuard::Busy(WayOf(target), now, g_usedMs.load(), state.levelChangedMs);
}

void Keep(const Play::Lifecycle& state, const EntityModel::Entity& target, uint64_t now) {
	if (ActWatch::Owes(target)) {
		AsyncLog::InfoF(g_context, "[way-out] %s: already being taken, one answer serves both presses", target.name.c_str());
		return;
	}
	WaitingOrder::Order replaced;
	if (!KeyboardService::Waiting().WaitForWay(state.session, state.level, replaced)) {
		ScreenReader::Withhold(Play::NameOf(target), "outcome", "replaced"); // an order pressed after this one waits already
		return;
	}
	if (replaced) Dropped("replaced");
	g_target = {};
	g_target.entity = target;
	g_nextLook = now + LookMs;
	AsyncLog::InfoF(g_context, "[way-out] %s: kept for %llu ms, a change of area settles", target.name.c_str(),
		static_cast<unsigned long long>(WarpGuard::Left(WayOf(target), now, g_usedMs.load(), state.levelChangedMs)));
	ScreenReader::Outcome(Play::Format(Strings::Current().outcomeWaiting, Name().c_str()), target.id);
}

void Dropped(const char* reason) { ScreenReader::Withhold(Name(), "outcome", reason); }

std::optional<EntityModel::Entity> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now) {
	auto& waiting = KeyboardService::Waiting();
	if (waiting.What() != WaitingOrder::Behind::Way) return std::nullopt;
	if (inPlay && now >= g_nextLook) {
		g_nextLook = now + LookMs;
		if (Play::Scene scene; Play::Look(state, scene, true, true))
			CurrentTarget::Observe(g_target, Play::ReadingOf(state, scene, &g_target.entity, false));
	}
	switch (waiting.LookAtWay({.session = state.ready ? state.session : 0, .level = state.level, .inPlay = inPlay,
		.busy = Busy(state, g_target.entity, now), .lost = g_target.loss != CurrentTarget::Loss::None})) {
	case Step::Wait:     break;
	case Step::Go:
		AsyncLog::InfoF(g_context, "[way-out] %s: the wait is over", g_target.entity.name.c_str());
		return g_target.entity;
	case Step::Gone:     SayGone("it is gone"); break;
	case Step::Left:     SayGone("the player is in another area"); break;
	case Step::TookOver: Dropped("player took over"); break;
	case Step::NoGame:   Dropped("game left"); break;
	}
	return std::nullopt;
}
}
