#include "game_session.h"

#include "async_log.h"

#include <windows.h>
#include <cstdio>
#include <mutex>
#include <optional>
#include <vector>

namespace D2RAccess::GameSession {
namespace {
using Told = D2RL::Lifecycle::GameplayEventKind;

struct Subscriber { const char* name = ""; Kinds kinds = 0; Handler handler = nullptr; };

std::mutex g_stateMutex;
Play::Lifecycle g_state;
// Held while handlers run, so that Unsubscribe waits for one under way, as the loader's own unregistering does.
std::mutex g_subscriberMutex;
std::vector<Subscriber> g_subscribers;
const D2RL::PluginContext* g_context = nullptr;
const D2RL::LifecycleService* g_lifecycle = nullptr;
std::vector<D2RL::Lifecycle::ListenerHandle> g_listeners;

std::optional<Kind> KindOf(Told told) {
	switch (told) {
	case Told::GameJoined:        return Kind::Joined;
	case Told::GameLeft:          return Kind::Left;
	case Told::LocalPlayerReady:  return Kind::Ready;
	case Told::ActChanged:        return Kind::Act;
	case Told::LevelChanged:      return Kind::Level;
	case Told::PlayerResurrected: return Kind::Revived;
	case Told::QuestCompleted:    return Kind::QuestDone;
	default:                      return std::nullopt;
	}
}

const char* Name(Kind kind) {
	switch (kind) {
	case Kind::Joined:    return "joined";
	case Kind::Left:      return "left";
	case Kind::Ready:     return "player ready";
	case Kind::Act:       return "act";
	case Kind::Level:     return "level";
	case Kind::Revived:   return "resurrected";
	case Kind::QuestDone: return "quest done";
	}
	return "";
}

Play::Lifecycle After(Play::Lifecycle state, Kind kind, const D2RL::Lifecycle::GameplayEvent& event, uint64_t now) {
	// Neither says anything of where the player is.
	if (kind == Kind::QuestDone) return state;
	if (kind == Kind::Revived) { ++state.revivals; return state; }
	state.session = event.sessionGeneration;
	switch (kind) {
	case Kind::Joined:
	case Kind::Left:
		state.ready = false;
		state.level = state.cameFrom = 0;
		state.levelChangedMs = 0;
		break;
	case Kind::Ready:
		state.ready = true;
		state.player = event.playerId;
		state.level = state.cameFrom = 0;
		break;
	case Kind::Act:
		state.level = 0;
		state.levelChangedMs = now;
		break;
	case Kind::Level:
		// The level left is the way back; the first level of a game has none.
		state.cameFrom = event.previousValue > 0 ? event.previousValue : 0;
		state.level = event.currentValue;
		state.levelChangedMs = now;
		break;
	case Kind::Revived:
	case Kind::QuestDone: break;
	}
	++state.revision;
	return state;
}

void Tell(const D2RL::PluginContext* context, const Event& event) {
	std::lock_guard lock(g_subscriberMutex);
	for (const auto& subscriber : g_subscribers) {
		if (!(subscriber.kinds & static_cast<Kinds>(event.kind))) continue;
		try {
			subscriber.handler(context, event);
		} catch (...) {
			AsyncLog::ErrorF(context, "[session] %s failed on \"%s\"; the others are told", subscriber.name, Name(event.kind));
		}
	}
}

void Log(const D2RL::PluginContext* context, const Event& event, const D2RL::Lifecycle::GameplayEvent& told) {
	char change[48]{};
	if (event.kind == Kind::Act || event.kind == Kind::Level) std::snprintf(change, sizeof(change), " %d from %d", told.currentValue, told.previousValue);
	AsyncLog::InfoF(context, "[session] %s%s: game %llu, player %u, ready=%d", Name(event.kind), change,
		static_cast<unsigned long long>(event.session), event.player, event.now.ready ? 1 : 0);
}

void __cdecl OnGameplay(const D2RL::PluginContext* context, const D2RL::Lifecycle::GameplayEvent* told, void*) noexcept {
	if (!D2RL::Lifecycle::HasGameplayEventField(told, D2RL::Lifecycle::GameplayEventRequiredSize)) return;
	const auto kind = KindOf(told->kind);
	if (!kind) return;
	Event event{.kind = *kind, .player = told->playerId, .session = told->sessionGeneration, .quest = told->questRecordId, .difficulty = told->difficulty};
	{
		std::lock_guard lock(g_stateMutex);
		event.before = g_state;
		g_state = After(g_state, *kind, *told, GetTickCount64());
		event.now = g_state;
	}
	Log(context, event, *told);
	Tell(context, event);
}

bool Listen(const D2RL::PluginContext* context, Told kind) {
	const D2RL::Lifecycle::GameplayEventListener listener{.structSize = D2RL::Lifecycle::GameplayEventListenerSize, .kind = kind, .callback = OnGameplay};
	D2RL::Lifecycle::ListenerHandle handle = D2RL::Lifecycle::InvalidHandle;
	if (g_lifecycle->registerGameplayEventListener(context, &listener, &handle) != D2RL::Lifecycle::Result::Success) return false;
	g_listeners.push_back(handle);
	return true;
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context || Available()) return false;
	if (context->QueryService(&g_lifecycle) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasLifecycleServiceField(g_lifecycle, D2RL::LifecycleServiceRequiredSize)) { g_lifecycle = nullptr; return false; }
	g_context = context;
	for (const auto kind : {Told::GameJoined, Told::GameLeft, Told::LocalPlayerReady, Told::ActChanged, Told::LevelChanged})
		if (!Listen(context, kind)) { Unregister(); return false; }
	// Without one of these the game can still be followed.
	for (const auto kind : {Told::PlayerResurrected, Told::QuestCompleted})
		if (!Listen(context, kind)) AsyncLog::WarnF(context, "[session] \"%s\" is not told by this loader.", Name(*KindOf(kind)));
	return true;
}

void Unregister() {
	if (g_context && g_lifecycle) for (const auto handle : g_listeners) (void)g_lifecycle->unregisterGameplayEventListener(g_context, handle);
	g_listeners.clear();
	g_context = nullptr;
	g_lifecycle = nullptr;
	{ std::lock_guard lock(g_subscriberMutex); g_subscribers.clear(); }
	std::lock_guard lock(g_stateMutex);
	g_state = {};
}

bool Available() { return g_lifecycle != nullptr; }

Play::Lifecycle Now() {
	std::lock_guard lock(g_stateMutex);
	return g_state;
}

bool Subscribe(const char* name, Kinds kinds, Handler handler) {
	if (!Available() || !handler) return false;
	std::lock_guard lock(g_subscriberMutex);
	std::erase_if(g_subscribers, [&](const Subscriber& subscriber) { return subscriber.handler == handler; });
	g_subscribers.push_back({name, kinds, handler});
	return true;
}

void Unsubscribe(Handler handler) {
	std::lock_guard lock(g_subscriberMutex);
	std::erase_if(g_subscribers, [&](const Subscriber& subscriber) { return subscriber.handler == handler; });
}
}
