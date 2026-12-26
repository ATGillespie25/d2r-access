#include "known_ground_service.h"

#include "async_log.h"
#include "corpse_memory.h"
#include "keyboard_service.h"
#include "known_ground.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_world.h"
#include "party_trail.h"
#include "terrain_service.h"

#include <windows.h>
#include <algorithm>
#include <chrono>
#include <map>
#include <optional>

namespace D2RAccess::KnownGroundService {
namespace {
using KnownGround::Ids;
using NativeRooms::Room;
using Play::Lifecycle;
using Radar::Position;

// Policy. A run covers some 6 cells between two looks, a fifth of the way to the screen's edge.
constexpr uint64_t PollMs = 250;
// What was found is logged when it changed, and no more often than this.
constexpr uint64_t LogMs = 5000;
// A member's changes of place in the roster are logged no more often than this.
constexpr uint64_t RosterLogMs = 1000;
constexpr unsigned PathFraction = 16; // NativeActions::MoveState positions are 16.16 fixed point

const D2RL::PluginContext* g_context = nullptr;
uint64_t g_session = 0, g_nextPoll = 0, g_nextLog = 0;
// The rooms the player's own screen has touched, by level: known to a walk, but explored only once the
// automap draws them, so neither the scanner nor H is told.
std::map<int, Ids> g_screens;
PartyTrail::Ledger g_friends;
std::map<uint32_t, uint64_t> g_rosterLogged;
double g_slowestMs = 0;
struct Counted {
	int level = 0;
	size_t explored = 0, friends = 0, screen = 0, points = 0;
	bool operator==(const Counted&) const = default;
};
Counted g_logged;

void Enter(uint64_t session) {
	if (session == g_session) return;
	g_session = session;
	g_screens.clear();
	g_friends.Clear();
	g_rosterLogged.clear();
	g_logged = {};
}

std::vector<Room> LevelRooms(int level) {
	std::vector<Room> rooms;
	(void)NativeRooms::Read(NativeWorld::PlayerRoom(), rooms, level);
	return rooms;
}

std::optional<Position> Standing() {
	const auto state = NativeActions::ReadMoveState();
	if (!state.read) return std::nullopt;
	return Position{static_cast<double>(state.x >> PathFraction), static_cast<double>(state.y >> PathFraction)};
}

void FollowFriends(const Lifecycle& state, uint64_t now) {
	std::vector<CorpseMemory::Owner> owners;
	if (!NativeEntities::ReadRosterCorpses(state.player, owners)
		|| std::none_of(owners.begin(), owners.end(), [](const auto& owner) { return owner.partyMember; })) return;
	std::vector<PartyTrail::Sample> samples;
	for (const auto& owner : owners)
		samples.push_back({owner.id, static_cast<int>(owner.level), owner.located ? owner.position : Position{}, false, owner.partyMember});
	std::vector<EntityRadar::Entity> loaded;
	if (NativeEntities::ReadPlayersHere(state.player, state.level, loaded))
		for (const auto& unit : loaded)
			samples.push_back({unit.id, state.level, unit.position, true, std::any_of(owners.begin(), owners.end(),
				[&](const auto& owner) { return owner.id == unit.id && owner.partyMember; })});
	g_friends.Observe(state.session, state.player, samples, now);
	for (const auto& moved : g_friends.TakeMoved()) {
		auto& logged = g_rosterLogged[moved.member];
		if (now - logged < RosterLogMs) continue;
		logged = now;
		AsyncLog::InfoF(g_context, "[known] roster: member %u level %d at %.0f,%.0f, %llu ms after the last", moved.member, moved.level,
			moved.at.x, moved.at.y, static_cast<unsigned long long>(moved.afterMs));
	}
	if (const int full = g_friends.TakeFull())
		AsyncLog::WarnF(g_context, "[known] level %d holds %zu points of friends' trails, and takes no more", full, g_friends.Points(full));
}

void Log(const Lifecycle& state, const std::vector<Room>& rooms, Position player, uint64_t now) {
	if (now < g_nextLog) return;
	g_nextLog = now + LogMs;
	const Counted counted{state.level, TerrainService::OwnExploredRooms(state.level, rooms, player).rooms.size(),
		g_friends.Touched(state.level, rooms).size(), g_screens[state.level].size(), g_friends.Points(state.level)};
	if (counted != g_logged)
		AsyncLog::InfoF(g_context, "[known] level=%d explored=%zu friends=%zu screen=%zu points=%zu ms=%.2f", counted.level, counted.explored,
			counted.friends, counted.screen, counted.points, g_slowestMs);
	g_logged = counted;
	g_slowestMs = 0;
}
}

void Tick() {
	const uint64_t now = GetTickCount64();
	if (now < g_nextPoll || !KeyboardService::Playing()) return;
	g_nextPoll = now + PollMs;
	const auto state = KeyboardService::State();
	if (!state.ready || !state.level) return;
	Enter(state.session);
	const auto started = std::chrono::steady_clock::now();
	const auto rooms = LevelRooms(state.level);
	const auto player = Standing();
	if (player) KnownGround::Touch(*player, rooms, g_screens[state.level]);
	FollowFriends(state, now);
	(void)g_friends.Touched(state.level, rooms); // found a few at a time here, not all at the next key
	g_slowestMs = std::max(g_slowestMs, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
	if (player && !rooms.empty()) Log(state, rooms, *player, now);
}

void Forget(int level) {
	g_screens.erase(level);
	g_friends.Forget(level);
}

std::vector<Room> FriendRooms(int level, const std::vector<Room>& rooms) {
	std::vector<Room> found;
	if (KeyboardService::State().session != g_session) return found; // another game's
	const auto& touched = g_friends.Touched(level, rooms);
	if (touched.empty()) return found;
	std::copy_if(rooms.begin(), rooms.end(), std::back_inserter(found), [&](const Room& room) { return touched.contains(room.id); });
	return found;
}

std::vector<Room> FriendsOnly(int level, const std::vector<Room>& rooms, Position player) {
	auto found = FriendRooms(level, rooms);
	if (found.empty()) return found;
	const auto own = TerrainService::OwnExploredRooms(level, rooms, player).rooms;
	std::erase_if(found, [&](const Room& room) { return std::any_of(own.begin(), own.end(), [&](const Room& known) { return known.id == room.id; }); });
	return found;
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Reset() {
	Enter(0);
	g_nextPoll = g_nextLog = 0;
	g_slowestMs = 0;
	g_context = nullptr;
}
}
