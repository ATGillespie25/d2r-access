#include "click_service.h"

#include "act_outcome.h"
#include "act_watch.h"
#include "async_log.h"
#include "click_watch.h"
#include "combat_target.h"
#include "current_target.h"
#include "hand_notice.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_click.h"
#include "native_hover.h"
#include "skill_key_service.h"
#include "target_service.h"
#include "walk_orders.h"
#include "way_out.h"

#include <atomic>

namespace D2RAccess::ClickService {
namespace {
using ClickWatch::Event;
using EntityRadar::Entity;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<bool> g_enabled{false}, g_lockout{true};
ClickWatch::Watch g_watch;
Entity g_target;
bool g_inPlace = false;
uint64_t g_orders = 0; // how many commands the game had given as the button went down

bool Enemy(const Entity& entity) { return entity.kind == EntityRadar::Kind::Enemy; }

bool Ours(const Entity& target, const char* why) {
	AsyncLog::InfoF(g_context, "[native-click] F on id=%u unit=%u goes the mod's way: %s", target.id, target.unit, why);
	return false;
}

void LetUp() noexcept {
	g_watch.LetUp();
	const auto taken = NativeClick::Release(g_target.position, WalkOrders::Runs());
	NativeHover::Release(); // the game's release does this too, unless it was refused
	AsyncLog::InfoF(g_context, "[native-click] click up: called=%d taken=%d",
		taken ? 1 : 0, taken.value_or(false) ? 1 : 0);
}

ClickWatch::Sight Look(uint64_t now) {
	using ClickWatch::Pending;
	ClickWatch::Sight sight{.ms = now};
	const auto order = NativeActions::LastGameOrder();
	sight.sent = order.count != g_orders && ClickWatch::Answers(order.op, order.a, order.b, g_target.unit, g_target.id, Enemy(g_target));
	if (const auto waits = NativeClick::Awaited()) sight.pending = waits->type == g_target.unit && waits->id == g_target.id ? Pending::Ours : Pending::Other;
	const auto body = NativeActions::ReadMoveState();
	sight.still = body.read && ActOutcome::BodyOf(body.mode) == ActOutcome::Body::Still;
	return sight;
}

const char* Word(Event event) {
	static constexpr const char* Words[] = {"nothing yet", "the game sent its use", "the game did nothing with it", "the character got nowhere", "the game is on its way to something else"};
	return Words[static_cast<size_t>(event)];
}

// What came of the click so far. The thing, when it is left for the mod's own way.
std::optional<Left> Advance(const Play::Lifecycle& state, uint64_t now) {
	const bool walked = g_watch.Walked();
	const Event event = g_watch.Tick(Look(now));
	if (!walked && g_watch.Walked()) AsyncLog::Info(g_context, "[native-click] the game walks up, its use is still to come");
	if (event == Event::Nothing) return std::nullopt;
	AsyncLog::InfoF(g_context, "[native-click] click on id=%u: %s, %llu ms after the press", g_target.id, Word(event),
		static_cast<unsigned long long>(g_watch.Since(now)));
	if (event == Event::Stuck) NativeClick::Forget();
	MovementService::End("the click is over", false);
	switch (event) {
	case Event::Sent: {
		WayOut::Used(g_target, now);
		const auto at = NativeActions::ReadMoveState();
		if (g_target.padClass && at.read) MovementService::WatchPad(state, g_target, at.Cell(), now);
		ActWatch::Start(state, g_target, now);
		return std::nullopt;
	}
	case Event::Dropped:
	case Event::Stuck:
		// Switched off meanwhile, the game's commands are not seen: it may have been used after all.
		if (g_enabled.load()) return Left{g_target, g_inPlace};
		return std::nullopt;
	default: return std::nullopt;
	}
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

bool SetEnabled(bool on) {
	if (on && (!NativeClick::Available() || !NativeActions::SeesGameOrders())) {
		AsyncLog::Info(g_context, "[native-click] click stays off: the game's function cannot be called, or its commands cannot be seen.");
		return false;
	}
	g_enabled = on;
	g_lockout = true;
	NativeActions::SetTracing(NativeActions::Tracer::Click, on);
	AsyncLog::InfoF(g_context, "[native-click] click %s, lockout on", on ? "on" : "off");
	return true;
}
bool Enabled() { return g_enabled.load(); }

bool SetLockout(bool on) {
	if (!g_enabled.load()) return false;
	g_lockout = on;
	AsyncLog::InfoF(g_context, "[native-click] lockout %s", on ? "on" : "off");
	return true;
}
bool Lockout() { return g_lockout.load(); }

bool Take(const Play::Lifecycle& state, Radar::Position player, const Entity& target, bool inPlace, bool named, uint64_t now) {
	if (!g_enabled.load()) return false;
	if (!NativeClick::Available()) return Ours(target, "the game's function cannot be called");
	if (target.unit == Entity::NoUnit) return Ours(target, "it is a place, not a thing");
	if (!CombatTarget::OnScreen(player, target.position)) return Ours(target, "it is off the screen");
	// The mod's own way says what is to be said of it.
	if (g_lockout.load() && WayOut::Busy(state, target, now)) return Ours(target, "a way out is still being taken");
	const bool enemy = Enemy(target);
	if (enemy && SkillKeyService::Owes(NativeActions::Hand::Left)) return Ours(target, "the left hand is not back yet");
	// A click with an item in hand would drop it.
	if (HandNotice::Holding(g_context)) {
		if (enemy) return Ours(target, "an item is in hand");
		HandNotice::Say(g_context, true, "on a click");
		return true;
	}
	// A second click on the same thing goes to the game as it is, to see what the game makes of it.
	const bool again = g_watch.Active() && CurrentTarget::Same(g_target, target);
	if (again && g_watch.Down()) return true;
	if (!again) MovementService::End("a click", false);
	if (!NativeHover::Hold(target.unit, target.id)) {
		if (again) return true;
		return Ours(target, "the game does not take it for what the pointer is on");
	}
	g_orders = NativeActions::LastGameOrder().count;
	const auto taken = NativeClick::Press(target.position, enemy && inPlace, WalkOrders::Runs());
	AsyncLog::InfoF(g_context, "[native-click] click down on id=%u unit=%u at=%.0f,%.0f name=%s%s: called=%d taken=%d lockout=%d", target.id, target.unit,
		target.position.x, target.position.y, target.name.c_str(), again ? ", again" : "", taken ? 1 : 0, taken.value_or(false) ? 1 : 0, g_lockout.load() ? 1 : 0);
	if (!taken.value_or(false)) {
		NativeHover::Release();
		if (again) return true; // the first click goes on
		return Ours(target, "the game did not take the click");
	}
	g_target = target;
	g_inPlace = inPlace;
	g_watch.Press(now);
	MovementService::StartClick();
	// A blow at once speaks for itself.
	const bool walks = NativeClick::Awaited().has_value();
	if (!named && (!enemy || walks)) TargetService::SayStart(target);
	// In reach the use has left already: a second press in this same update must know of it.
	(void)Advance(state, now);
	return true;
}

std::optional<Left> Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now) {
	if (g_watch.DueUp(now)) LetUp();
	if (!g_watch.Active()) return std::nullopt;
	// A panel that its use opened may be up already; anything else that takes the keys ends the walk (MovementService::End).
	if (!inPlay && !Look(now).sent) return std::nullopt;
	return Advance(state, now);
}

void Abandon() noexcept {
	if (!g_watch.Active()) return;
	g_watch.Stop();
	AsyncLog::InfoF(g_context, "[native-click] click on id=%u ends: something else takes the character", g_target.id);
	if (g_watch.Down()) LetUp();
	NativeClick::Forget();
}

void Reset() noexcept {
	Abandon();
	if (g_watch.Down()) NativeHover::Release();
	g_watch.Clear();
}
}
