#pragma once

#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>
#include <cstdint>

// The one owner of the game being played: who the player is, which game, which level. Only it listens to the
// loader's gameplay events. A service asks Now, or subscribes to what must be done at the event itself.
namespace D2RAccess::GameSession {
enum class Kind : uint32_t { Joined = 1 << 0, Left = 1 << 1, Ready = 1 << 2, Act = 1 << 3, Level = 1 << 4, Revived = 1 << 5, QuestDone = 1 << 6 };
using Kinds = uint32_t;
constexpr Kinds operator|(Kind a, Kind b) { return static_cast<Kinds>(a) | static_cast<Kinds>(b); }
constexpr Kinds operator|(Kinds a, Kind b) { return a | static_cast<Kinds>(b); }
inline constexpr Kinds Games = Kind::Joined | Kind::Left | Kind::Ready; // one game ends or another begins
inline constexpr Kinds Places = Games | Kind::Act | Kind::Level;
inline constexpr Kinds PlacesAndLives = Places | Kind::Revived;

struct Event {
	Kind kind = Kind::Joined;
	// `now` is what Now() answers from this event on.
	Play::Lifecycle before, now;
	// As the event names them. A finished quest can be told of another game or player than `now`, which it never changes.
	uint32_t player = 0;
	uint64_t session = 0;
	uint32_t quest = 0, difficulty = 0;
};
// Called on the UI thread, in the order subscribed. What it throws is caught and logged, and the others are still told.
using Handler = void (*)(const D2RL::PluginContext* context, const Event& event);

// Before the first Subscribe. False without the loader's events: then no game is ever ready.
bool Register(const D2RL::PluginContext* context);
void Unregister();
bool Available();

// The game and level the player is in. Any thread. Events come on the UI thread between two updates, so within
// one update every answer is the same.
Play::Lifecycle Now();

// False when the events are not to be had. One subscription for each handler; `name` is for the log.
bool Subscribe(const char* name, Kinds kinds, Handler handler);
// Once it returns, the handler is not running and is not called again. Not from a handler, nor holding a lock one takes.
void Unsubscribe(Handler handler);
}
