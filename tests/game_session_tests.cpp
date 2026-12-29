// The one owner of the game being played: what it says after each of the loader's events, in the order the game
// sends them, and what it tells its subscribers.
#include "game_session.h"
#include "test_support.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
using Told = D2RL::Lifecycle::GameplayEventKind;
using GameSession::Kind;

std::vector<std::pair<D2RL::Lifecycle::ListenerHandle, D2RL::Lifecycle::GameplayEventListener>> listeners;
D2RL::Lifecycle::ListenerHandle lastHandle = 0;
std::vector<Told> refused;
bool serviceThere = true;

auto Listen(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEventListener* listener, D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
	if (std::ranges::find(refused, listener->kind) != refused.end()) return D2RL::Lifecycle::Result::Unavailable;
	*handle = ++lastHandle;
	listeners.push_back({lastHandle, *listener});
	return D2RL::Lifecycle::Result::Success;
}
auto Unlisten(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle handle) noexcept -> D2RL::Lifecycle::Result {
	std::erase_if(listeners, [&](const auto& one) { return one.first == handle; });
	return D2RL::Lifecycle::Result::Success;
}
const D2RL::LifecycleService lifecycle{.serviceSize = D2RL::LifecycleServiceSize, .serviceVersion = D2RL::LifecycleService::AbiVersion,
	.registerGameplayEventListener = Listen, .unregisterGameplayEventListener = Unlisten};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** service) noexcept -> D2RL::ServiceQueryResult {
	if (!serviceThere || id != D2RL::ServiceId::Lifecycle) return D2RL::ServiceQueryResult::Unavailable;
	*service = &lifecycle;
	return D2RL::ServiceQueryResult::Success;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

void Send(Told kind, uint64_t session, uint32_t player = 1, int current = 0, int previous = 0) {
	const D2RL::Lifecycle::GameplayEvent event{.structSize = D2RL::Lifecycle::GameplayEventSize, .kind = kind, .playerId = player,
		.sessionGeneration = session, .previousValue = previous, .currentValue = current, .difficulty = 2, .questRecordId = 7};
	const auto now = listeners;
	for (const auto& [handle, listener] : now) if (listener.kind == kind) listener.callback(&context, &event, nullptr);
}
// As the loader tells of a game entered: all at once (scratch log s8.log, 2026-12-28, 16:53:18.813; the -1 is
// from PluginSDK's lifecycle_events.h).
void Enter(uint64_t session, uint32_t player, int act, int level) {
	Send(Told::GameJoined, session, player);
	Send(Told::LocalPlayerReady, session, player);
	Send(Told::ActChanged, session, player, act, -1);
	Send(Told::LevelChanged, session, player, level, -1);
	Send(Told::TownChanged, session, player, 1, 0);
}

std::vector<std::string> told;
std::vector<GameSession::Event> events;
std::string errors;
const char* Word(Kind kind) {
	switch (kind) {
	case Kind::Joined: return "joined";
	case Kind::Left: return "left";
	case Kind::Ready: return "ready";
	case Kind::Act: return "act";
	case Kind::Level: return "level";
	case Kind::Revived: return "revived";
	case Kind::QuestDone: return "quest";
	}
	return "?";
}
void First(const D2RL::PluginContext*, const GameSession::Event& event) {
	told.push_back(std::string("first ") + Word(event.kind));
	events.push_back(event);
	const auto now = GameSession::Now();
	Check(now.revision == event.now.revision && now.level == event.now.level && now.session == event.now.session,
		"while the subscribers are told, every reader already has the new state");
}
void Throws(const D2RL::PluginContext*, const GameSession::Event&) { throw std::runtime_error("a service failed"); }
void Last(const D2RL::PluginContext*, const GameSession::Event& event) { told.push_back(std::string("last ") + Word(event.kind)); }

void Fresh() {
	GameSession::Unregister();
	Check(listeners.empty(), "unregistering takes every listener back");
	told.clear(); events.clear(); refused.clear(); errors.clear();
	serviceThere = true;
	Check(GameSession::Register(&context) && GameSession::Available(), "it listens where the loader offers its events");
}

// s8.log, 2026-12-28: game 2 entered in the Rogue Encampment at 16:53:18, the Blood Moor at 16:54:03, left at 16:54:50.
void OneGame() {
	Fresh();
	Check(!GameSession::Now().ready && GameSession::Now().revision == 0, "before a game there is none");
	Send(Told::GameJoined, 2);
	Check(!GameSession::Now().ready && GameSession::Now().session == 2, "joined, the game is known and the player not yet there");
	Send(Told::LocalPlayerReady, 2, 1);
	auto now = GameSession::Now();
	Check(now.ready && now.player == 1 && now.level == 0, "the player is ready before the level is told");
	Send(Told::ActChanged, 2, 1, 0, -1);
	Check(GameSession::Now().ready && GameSession::Now().level == 0, "and the act does not tell it");
	Send(Told::LevelChanged, 2, 1, 1, -1);
	now = GameSession::Now();
	Check(now.level == 1 && now.cameFrom == 0 && now.levelChangedMs, "the first level of a game was come to from none");
	const int entered = now.revision;
	Send(Told::TownChanged, 2, 1, 1, 0);
	Check(GameSession::Now().revision == entered, "what nobody asks after is not listened to");
	Send(Told::LevelChanged, 2, 1, 2, 1);
	now = GameSession::Now();
	Check(now.level == 2 && now.cameFrom == 1 && now.revision == entered + 1, "a level walked into names the one behind");
	Send(Told::GameLeft, 2, 1);
	now = GameSession::Now();
	Check(!now.ready && now.level == 0 && now.cameFrom == 0 && now.levelChangedMs == 0, "left, there is no player and no level");
}

void AnotherAct() {
	Fresh();
	Enter(2, 1, 0, 1);
	Send(Told::ActChanged, 2, 1, 1, 0);
	Check(GameSession::Now().ready && GameSession::Now().level == 0, "between two acts the old level is over and the new not told");
	Send(Told::LevelChanged, 2, 1, 40, 1);
	Check(GameSession::Now().level == 40 && GameSession::Now().cameFrom == 1, "then the new act's level");
}

// session5.log, 2026-12-28: game 2 left at 02:27:50 and game 4 entered at 02:28:06, and nothing was told of a game 3.
void Rejoined() {
	Fresh();
	Check(GameSession::Subscribe("first", GameSession::Places, First), "a service subscribes");
	Enter(2, 1, 0, 1);
	const int first = GameSession::Now().revision;
	told.clear(); events.clear();
	// Both before the next update: no reader polling once an update could tell it from a change of level.
	Send(Told::GameLeft, 2, 1);
	Enter(4, 9, 0, 1);
	Check(told == std::vector<std::string>{"first left", "first joined", "first ready", "first act", "first level"},
		"a game left and another entered between two updates are told one by one, in order");
	Check(events[0].before.session == 2 && events[0].now.session == 2 && events[1].before.session == 2 && events[1].now.session == 4,
		"with the game before and the game after");
	const auto now = GameSession::Now();
	Check(now.ready && now.session == 4 && now.player == 9 && now.level == 1, "the new game has its own number and its own player");
	Check(now.revision != first, "and the same level in it is another turn");
}

void Death() {
	Fresh();
	GameSession::Subscribe("first", GameSession::Places, First);
	GameSession::Subscribe("last", GameSession::PlacesAndLives, Last);
	Enter(2, 1, 0, 1);
	told.clear();
	const auto before = GameSession::Now();
	Send(Told::PlayerResurrected, 2, 1);
	const auto now = GameSession::Now();
	Check(told == std::vector<std::string>{"last revived"}, "only who asked after it is told of a player up again");
	Check(now.revision == before.revision && now.Turns() != before.Turns(), "it is a turn for those that start afresh after a death, and no other place");
	Check(now.ready && now.level == 1, "the player is where he was told to be");
}

void QuestsOfOthers() {
	Fresh();
	GameSession::Subscribe("first", GameSession::Games | Kind::QuestDone, First);
	Enter(4, 1, 0, 1);
	const auto before = GameSession::Now();
	events.clear();
	Send(Told::QuestCompleted, 3, 5);
	const auto now = GameSession::Now();
	Check(events.size() == 1 && events[0].session == 3 && events[0].player == 5 && events[0].quest == 7 && events[0].difficulty == 2,
		"a finished quest comes with the game and the player it names");
	Check(now.session == 4 && now.player == 1 && now.revision == before.revision && events[0].now.session == 4, "which do not become ours");
}

void Subscribers() {
	Fresh();
	GameSession::Subscribe("first", GameSession::Games, First);
	GameSession::Subscribe("broken", GameSession::Games, Throws);
	GameSession::Subscribe("last", GameSession::Games, Last);
	Send(Told::GameJoined, 2);
	Check(told == std::vector<std::string>{"first joined", "last joined"}, "they are told in the order they subscribed, and one that fails stops none");
	Check(errors.find("broken") != std::string::npos, "the log names the one that failed");
	GameSession::Unsubscribe(First);
	Send(Told::LocalPlayerReady, 2);
	Check(told.back() == "last ready" && told.size() == 3, "one that is gone is not told");
	GameSession::Subscribe("last", GameSession::Games, Last);
	Send(Told::GameLeft, 2);
	Check(told.size() == 4, "one that subscribes twice is told once");
	GameSession::Unregister();
	Check(listeners.empty() && !GameSession::Available() && GameSession::Now().session == 0, "unregistered, there is no game");
	GameSession::Unregister();
	Check(!GameSession::Subscribe("last", GameSession::Games, Last), "and nothing to subscribe to");
}

void LoaderWithout() {
	Fresh();
	GameSession::Unregister();
	refused = {Told::ActChanged};
	Check(!GameSession::Register(&context) && listeners.empty(), "without one of the events that say where the player is it takes none");
	refused = {Told::PlayerResurrected, Told::QuestCompleted};
	Check(GameSession::Register(&context) && listeners.size() == 5, "without the others the game is still followed");
	GameSession::Unregister();
	refused.clear(); serviceThere = false;
	Check(!GameSession::Register(&context) && !GameSession::Available() && !GameSession::Now().ready, "nor without the service");
}
}

namespace D2RAccess::AsyncLog {
void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void WarnF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void ErrorF(const D2RL::PluginContext*, const char* format, ...) noexcept {
	va_list words;
	va_start(words, format);
	char line[256]{};
	std::vsnprintf(line, sizeof(line), format, words);
	va_end(words);
	errors += line;
}
}

int main() {
	OneGame();
	AnotherAct();
	Rejoined();
	Death();
	QuestsOfOthers();
	Subscribers();
	LoaderWithout();
	Passed();
}
