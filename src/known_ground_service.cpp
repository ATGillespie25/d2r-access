#include "known_ground_service.h"

#include "async_log.h"
#include "body_state.h"
#include "corpse_memory.h"
#include "crossing_memory.h"
#include "game_session.h"
#include "generated/level_flags.h"
#include "jump_service.h"
#include "keyboard_service.h"
#include "known_ground.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "native_entities.h"
#include "native_world.h"
#include "news.h"
#include "party_trail.h"
#include "pass_through.h"
#include "play_reach.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "seen_ground.h"
#include "speech_strings.h"
#include "terrain_service.h"
#include "zone_transitions.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>

namespace D2RAccess::KnownGroundService {
namespace {
using KnownGround::Ids;
using NativeRooms::Room;
using Play::Lifecycle;
using CollisionWorld::Position;

// Policy. A run covers some 6 cells between two looks, a fifth of the way to the screen's edge.
constexpr uint64_t PollMs = 250;
// What was found is logged when it changed, and no more often than this.
constexpr uint64_t LogMs = 5000;
// A member's changes of place in the roster are logged no more often than this.
constexpr uint64_t RosterLogMs = 1000;
// A walk under way asks what is explored again this often: the player's screen covers what is new meanwhile.
constexpr uint64_t ExploredMs = 1000;

const D2RL::PluginContext* g_context = nullptr;
uint64_t g_session = 0, g_nextPoll = 0, g_nextLog = 0;
// The rooms the player's own screen has touched, by level: known to a walk, but explored only once the
// automap draws them, so neither the scanner nor H is told.
std::map<int, Ids> g_screens;
SeenGround::Ledger g_seen; // the same, block by block
// By level, the rooms stood in during earlier games: as first read in this one, since a room counts as stood in from
// the first step into it.
std::map<int, Ids> g_before;
PartyTrail::Ledger g_friends;
std::map<uint32_t, uint64_t> g_rosterLogged;
double g_slowestMs = 0;
// The rooms a walk was refused with these known: no going to them helps until something else is known.
struct Refused { int level = 0; Ids known, rooms; };
Refused g_refused;
std::atomic<bool> g_walksUnseen{false}; // Ctrl+S walk-unseen

// What is explored of a level, the player's own and their friends', as last asked.
struct Explored {
	int level = 0;
	size_t rooms = 0; // of the level then: a room added since is asked about at once
	uint64_t at = 0;
	bool read = false;
	Ids ids;
};
std::optional<Explored> g_explored;
// The walk under way. One begun free for want of a reading stays free until it ends: it is not stopped halfway
// because the record came in.
struct Walk { int level = 0; bool free = false; };
Walk g_walk;
// The last verdict that let a walk go free for want of a reading, said in the log once a level.
int g_failedLevel = 0;
KnownGround::Verdict g_failed = KnownGround::Verdict::Limited;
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
	g_seen.Clear();
	g_before.clear();
	g_friends.Clear();
	g_rosterLogged.clear();
	g_logged = {};
	g_explored.reset();
	g_refused = {};
	g_walk = {};
	g_failedLevel = 0;
}

std::vector<Room> LevelRooms(int level) {
	std::vector<Room> rooms;
	(void)NativeRooms::Read(NativeWorld::PlayerRoom(), rooms, level);
	return rooms;
}

// Read once a game and level, without the room being stood in.
const Ids& StoodInBefore(int level, const std::vector<Room>& rooms, Position player) {
	static const Ids none;
	if (const auto found = g_before.find(level); found != g_before.end()) return found->second;
	const auto visited = TerrainService::VisitedRooms(level, rooms);
	if (visited.empty()) return none;
	const size_t here = NativeRooms::Containing(rooms, player);
	auto& ids = g_before[level];
	for (const auto& room : visited)
		if (here == NativeRooms::None || room.id != rooms[here].id) ids.insert(room.id);
	return ids;
}

const Explored& ExploredOf(int level, const std::vector<Room>& rooms, Position player, bool fresh, uint64_t now) {
	if (fresh || !g_explored || !g_explored->read || g_explored->level != level || g_explored->rooms != rooms.size() || now - g_explored->at >= ExploredMs) {
		const auto own = TerrainService::OwnExploredRooms(level, rooms, player);
		Explored explored{level, rooms.size(), now, own.read, g_friends.Touched(level, rooms)};
		for (const auto& room : own.rooms) explored.ids.insert(room.id);
		g_explored = std::move(explored);
	}
	return *g_explored;
}

// What walks know of the level round a player, before anything is added for where one goes.
struct Ground {
	std::vector<Room> rooms;
	Ids explored, known;
	KnownGround::Verdict verdict = KnownGround::Verdict::Limited;
};
Ground Survey(const Lifecycle& state, Position player, bool retreat, bool fresh, uint64_t now) {
	Enter(state.session);
	Ground ground;
	KnownGround::Facts facts{g_walksUnseen.load(), retreat,
		Generated::FindLevelFlags(state.level).town || PassThrough::Onward(static_cast<uint32_t>(state.level)) != 0};
	if (!facts.walksUnseen && !facts.retreat && !facts.shown) {
		ground.rooms = LevelRooms(state.level);
		KnownGround::Touch(player, ground.rooms, g_screens[state.level]);
		const auto& explored = ExploredOf(state.level, ground.rooms, player, fresh, now);
		facts.record = explored.read;
		ground.known = ground.explored = explored.ids;
		ground.known.insert(g_screens[state.level].begin(), g_screens[state.level].end());
	}
	ground.verdict = KnownGround::Judge(facts, ground.rooms, player);
	return ground;
}
Ids& RefusedWith(int level, const Ids& known) {
	if (g_refused.level != level || g_refused.known != known) g_refused = {level, known, {}};
	return g_refused.rooms;
}
void LogFailure(int level, KnownGround::Verdict verdict) {
	if (!KnownGround::Failed(verdict) || (g_failedLevel == level && g_failed == verdict)) return;
	g_failedLevel = level;
	g_failed = verdict;
	AsyncLog::WarnF(g_context, "[known] walks on level %d are not limited: %s", level, KnownGround::Name(verdict));
}

void AddTarget(const Lifecycle& state, const EntityModel::Entity& target, Position player, const std::vector<Room>& rooms, Ids& known) {
	const int margin = Play::Margin(target);
	KnownGround::Add({target.position, margin, target.kind == EntityModel::Kind::Room ? target.placeId : 0}, rooms, known);
	// A border is crossed where the walk is led to (BorderCrossing::Place), not at the middle that names it.
	if (!ZoneTransitions::Crosses(target)) return;
	for (const auto& crossing : CrossingMemory::All(state.session, state.level, target.destinationLevel, player))
		KnownGround::Add({crossing, margin}, rooms, known);
}

// Where to explore for a way to a target that unknown ground may be in the way of; none when no exploring
// would help, as far as the player can tell, or nothing unexplored can be entered.
std::optional<MapSurvey::Landmark> Hint(const Lifecycle& state, const EntityModel::Entity& target, const std::optional<LevelRoute::Area>& border) {
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return std::nullopt;
	auto ground = Survey(state, world.player, false, true, GetTickCount64());
	const auto* map = LevelMemory::Remember(state, world);
	const auto goal = LevelMemory::GoalOf(state, target, border);
	if (ground.verdict != KnownGround::Verdict::Limited || !map || !goal) return std::nullopt;
	KnownGround::AddLandings(LevelMemory::Links(state), ground.rooms, ground.known);
	const auto guess = map->Veiled(KnownGround::Unknown(ground.rooms, ground.known), LevelRoute::Ground::Unseen, map->Revision());
	if (!KnownGround::MayLeadOn(LevelMemory::ReachOn(state, guess, world), *goal)) return std::nullopt;
	std::vector<MapSurvey::Landmark> places;
	Ids enterable, own;
	if (!JumpService::Unexplored(state, places, enterable)) return std::nullopt;
	AddTarget(state, target, world.player, ground.rooms, own);
	std::vector<Room> offered;
	for (const auto& room : ground.rooms)
		if (enterable.contains(room.id) && !own.contains(room.id)
			&& std::any_of(places.begin(), places.end(), [&](const auto& place) { return place.entity.placeId == room.id; })) offered.push_back(room);
	const auto nearest = KnownGround::Nearest(target.position, offered);
	if (!nearest) return std::nullopt;
	return *std::find_if(places.begin(), places.end(), [&](const auto& place) { return place.entity.placeId == *nearest; });
}

void NoteRefused(const Lifecycle& state, Position player, uint64_t room) {
	auto ground = Survey(state, player, false, true, GetTickCount64());
	KnownGround::AddLandings(LevelMemory::Links(state), ground.rooms, ground.known);
	RefusedWith(state.level, ground.known).insert(room);
}

// The door, or what else can be opened or broken, that is in the way of a walk not cut off.
std::optional<EntityModel::Entity> InTheWay(const Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target,
	const std::optional<LevelRoute::Area>& border) {
	const auto spot = LevelMemory::InTheWay(state, world, target, border);
	std::vector<EntityModel::Entity> things;
	if (!spot || !NativeEntities::Read(state.player, state.session, things)) return std::nullopt;
	const auto away = [&](const EntityModel::Entity& thing) { return std::max(std::abs(thing.position.x - spot->x), std::abs(thing.position.y - spot->y)); };
	std::erase_if(things, [&](const EntityModel::Entity& thing) {
		// What the scanner never lists is not given away here either.
		const bool stands = thing.immobile || (thing.kind == EntityModel::Kind::Object && !thing.doorway && !thing.secretDoor);
		return !stands || away(thing) > Play::Margin(thing);
	});
	const auto nearest = std::min_element(things.begin(), things.end(), [&](const auto& a, const auto& b) { return away(a) < away(b); });
	return nearest == things.end() ? std::nullopt : std::optional(*nearest);
}

std::optional<Position> Standing() {
	const auto& body = BodyState::Now();
	if (!body.read) return std::nullopt;
	return Position{std::floor(body.at.x), std::floor(body.at.y)};
}

void FollowFriends(const Lifecycle& state, uint64_t now) {
	std::vector<CorpseMemory::Owner> owners;
	if (!NativeEntities::ReadRosterCorpses(state.player, owners)
		|| std::none_of(owners.begin(), owners.end(), [](const auto& owner) { return owner.partyMember; })) return;
	std::vector<PartyTrail::Sample> samples;
	for (const auto& owner : owners)
		samples.push_back({owner.id, static_cast<int>(owner.level), owner.located ? owner.position : Position{}, false, owner.partyMember});
	std::vector<EntityModel::Entity> loaded;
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
	const auto state = GameSession::Now();
	if (!state.ready || !state.level) return;
	Enter(state.session);
	const auto started = std::chrono::steady_clock::now();
	const auto rooms = LevelRooms(state.level);
	const auto player = Standing();
	if (player) {
		KnownGround::Touch(*player, rooms, g_screens[state.level]);
		g_seen.See(state.session, state.level, *player);
		if (!rooms.empty()) (void)StoodInBefore(state.level, rooms, *player); // before they walk into more
	}
	FollowFriends(state, now);
	(void)g_friends.Touched(state.level, rooms); // found a few at a time here, not all at the next key
	g_slowestMs = std::max(g_slowestMs, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
	if (player && !rooms.empty()) Log(state, rooms, *player, now);
}

bool WalksUnseen() { return g_walksUnseen.load(); }
void SetWalksUnseen(bool on) { g_walksUnseen = on; }

void Limit(const Lifecycle& state, CollisionWorld::World& world, const Play::Errand& errand) {
	const uint64_t now = GetTickCount64();
	Enter(state.session);
	const bool begins = errand.begins || g_walk.level != state.level;
	if (!begins && g_walk.free) return;
	auto ground = Survey(state, world.player, errand.retreat, begins, now);
	size_t unknown = 0;
	if (ground.verdict == KnownGround::Verdict::Limited) {
		LevelRoute::View::Limits limits;
		limits.begins = begins;
		for (const auto* target : {errand.heading, errand.goal})
			if (target && target->kind == EntityModel::Kind::Player) limits.as = LevelRoute::Ground::Unseen;
		// Where another player stands is no ground of its own: the walk meets it as it comes on screen.
		// Nor is a room walked to for itself: of its ground, and what closes it, nothing was told.
		Ids asked;
		for (const auto* target : {errand.heading, errand.goal}) {
			if (!target || limits.as != LevelRoute::Ground::Hidden) continue;
			if (target->kind == EntityModel::Kind::Room) asked.insert(target->placeId);
			else AddTarget(state, *target, world.player, ground.rooms, ground.known);
		}
		KnownGround::AddLandings(LevelMemory::Links(state), ground.rooms, ground.known);
		limits.unknown = KnownGround::Unknown(ground.rooms, ground.known);
		unknown = limits.unknown.size();
		const auto unseen = std::stable_partition(limits.unknown.begin(), limits.unknown.end(), [&](const Room& room) { return !asked.contains(room.id); });
		limits.unseen.assign(unseen, limits.unknown.end());
		limits.unknown.erase(unseen, limits.unknown.end());
		if (!unknown) ground.verdict = KnownGround::Verdict::AllKnown;
		else if (!LevelMemory::Limit(state, world, limits, now)) ground.verdict = KnownGround::Verdict::NoMap;
	}
	LogFailure(state.level, ground.verdict);
	if (begins) g_walk = {state.level, KnownGround::Failed(ground.verdict)};
	if (begins)
		AsyncLog::InfoF(g_context, "[known] a walk on level %d: %s, %zu of %zu rooms unknown, %zu explored", state.level,
			KnownGround::Name(ground.verdict), unknown, ground.rooms.size(), ground.explored.size());
}

std::optional<Ids> Enterable(const Lifecycle& state, const CollisionWorld::World& world) {
	auto ground = Survey(state, world.player, false, true, GetTickCount64());
	const auto* map = LevelMemory::Remember(state, world);
	if (ground.verdict != KnownGround::Verdict::Limited || !map) return std::nullopt;
	KnownGround::AddLandings(LevelMemory::Links(state), ground.rooms, ground.known);
	const auto reach = LevelMemory::ReachOn(state,
		map->Veiled(KnownGround::Unknown(ground.rooms, ground.known), LevelRoute::Ground::Hidden, map->Revision()), world);
	Ids enterable;
	for (const auto& room : ground.rooms)
		if (KnownGround::Enterable(reach, room, ground.known.contains(room.id))) enterable.insert(room.id);
	for (const uint64_t refused : RefusedWith(state.level, ground.known)) enterable.erase(refused);
	return enterable;
}

void SayNoWay(const Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target, const std::optional<LevelRoute::Area>& border, bool asked) {
	const auto& strings = Strings::Current();
	const auto* reach = LevelMemory::Reached(state, world);
	const auto goal = LevelMemory::GoalOf(state, target, border);
	const bool blocked = reach && goal && reach->Within(*goal) == LevelRoute::Reach::Answer::Reached;
	std::string text = Play::Format(blocked ? strings.walkBlocked : strings.walkNoRoute, Play::NameOf(target).c_str());
	const auto thing = blocked ? InTheWay(state, world, target, border) : std::nullopt;
	if (thing) text += ". " + Play::Describe(world, *thing, -1);
	// A door can be opened, and the room behind it gone to after all.
	else if (target.kind == EntityModel::Kind::Room) NoteRefused(state, world.player, target.placeId);
	// Only a walk that was held to known ground is helped by knowing more of it.
	const auto hint = !blocked && world.view && target.kind != EntityModel::Kind::Player ? Hint(state, target, border) : std::nullopt;
	if (hint) {
		text += ". " + MapSurveyService::Worded(*hint);
		JumpService::Suggest(state, hint->entity.placeId);
	}
	AsyncLog::InfoF(g_context, "[known] %s", text.c_str());
	if (asked) ScreenReader::Speak(text, true);
	else News::Note(News::Kind::Outcome, text, target.id);
}

void Forget(int level) {
	g_explored.reset();
	g_refused = {};
	g_screens.erase(level);
	g_seen.Forget(level);
	g_before[level].clear(); // not read again: the record is being forgotten with it
	g_friends.Forget(level);
}

std::function<bool(Position)> SeenBefore(const Lifecycle& state, Position player) {
	Enter(state.session);
	const auto* graph = LevelMemory::Rooms(state);
	if (!graph || graph->rooms.empty()) return {};
	g_seen.See(state.session, state.level, player);
	const auto& friends = g_friends.Touched(state.level, graph->rooms);
	const auto& before = StoodInBefore(state.level, graph->rooms, player);
	// The rooms that reach the screen or a little past it, picked out once and not for each cell asked about.
	constexpr CombatTarget::Screen screen{};
	constexpr double Reach = (screen.halfWidth + screen.halfHeight) / 2 + SeenGround::Ledger::Block * 2;
	std::vector<NativeRooms::Bounds> about;
	for (const auto& room : graph->rooms)
		if ((friends.contains(room.id) || before.contains(room.id)) && KnownGround::Away(player, NativeRooms::Subtiles(room)) <= Reach * 2)
			about.push_back(NativeRooms::Subtiles(room));
	return [level = state.level, about = std::move(about)](Position at) {
		return g_seen.Seen(level, at) || std::any_of(about.begin(), about.end(), [&](const NativeRooms::Bounds& room) {
			return NativeRooms::Contains(room, static_cast<int>(std::floor(at.x)), static_cast<int>(std::floor(at.y))); });
	};
}

std::vector<Room> FriendRooms(int level, const std::vector<Room>& rooms) {
	std::vector<Room> found;
	if (GameSession::Now().session != g_session) return found; // another game's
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
