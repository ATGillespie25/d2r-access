#include "movement_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "auto_walk.h"
#include "beacon.h"
#include "beacon_navigation.h"
#include "beacon_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "hand_notice.h"
#include "level_areas.h"
#include "level_memory.h"
#include "level_route.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_rooms.h"
#include "native_world.h"
#include "pad_links.h"
#include "pass_through.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "walk_orders.h"
#include "warp_guard.h"
#include "zone_transitions.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::MovementService {
namespace {
using EntityRadar::Entity;
using NativeActions::Unit;
using Play::Describe;
using Play::Distance;
using Play::Format;
using Play::HalfFootprint;
using Play::Lifecycle;
using Play::Look;
using Play::Margin;
using Play::ReadingOf;
using Play::SayAbsent;
using Play::Scene;
using Play::Steps;
using Play::TargetNow;
using Play::UseReach;
using Play::UseSteps;
using Radar::Position;

enum class Progress { Going, Arrived, Blocked, NoRoute, Unreadable, NotTaken };

// Policy, not game constants. Distances are collision subtiles.
constexpr uint64_t ActMs = 200;       // how often a walk, a fight or a retreat looks again
constexpr uint64_t UnreadMs = 2000;   // a walk that cannot read the world for this long is over
constexpr double CrossBy = 5;         // how far past an area border's crossing a walk goes on

const D2RL::PluginContext* g_context = nullptr;

Mode g_mode = Mode::Idle;
// What a walk, a use or a retreat heads for: a copy of the current target taken as it sets out, so
// choosing something else on the way does not turn it (TargetService::Held is what is chosen now).
CurrentTarget::Tracked g_order;
Entity& g_target = g_order.entity;
std::optional<Entity> g_goal; // what the order is on the way to: itself, or a thing past a teleport pad
uint64_t g_orderedMs = 0;
// A walk carried across the border of a level only passed through, to go on to the exit
// `destination` once read there; `since` 0 while the crossing is under way. docs/level-exits.md#pass-through-levels
struct Carried { uint64_t session = 0; int level = 0; uint32_t destination = 0; uint64_t since = 0; };
Carried g_walkOn;
constexpr uint64_t WalkOnWaitMs = 3000; // Policy: as long as the beacon waits for the same exit
std::optional<LevelRoute::Area> g_border; // a walk to an area border with no crossing known yet: the edge to reach
std::atomic<bool> g_retreatWay{true};      // Ctrl+S retreat-direction: a retreat's arrival says which way the way out is
Position g_walkFrom;        // where a walk to the target began
bool g_walkFromSet = false;
AutoWalk::Walker g_walker;
AutoWalk::Settings g_walk;
constexpr int MaxReroutes = 3; // Policy: how often a refused walk plans again before it is said to be blocked
int g_reroutes = 0;
std::vector<uint64_t> g_refused; // rooms an exploring walk gave up on, this level
uint64_t g_nextAct = 0;
uint64_t g_unreadSince = 0; // 0 while the world can be read
}

const std::vector<uint64_t>& GivenUp() { return g_refused; }
bool RetreatWay() { return g_retreatWay.load(); }
void SetRetreatWay(bool on) { g_retreatWay = on; }

namespace {
void CancelMovement(bool halt) noexcept {
	g_mode = Mode::Idle;
	g_walker.Stop();
	g_reroutes = 0;
	if (halt) (void)NativeActions::Halt();
}
}

void End(const char* reason, bool halt) {
	if (g_mode != Mode::Idle) AsyncLog::InfoF(g_context, "[keyboard] ended: %s", reason);
	ActWatch::Cancel("replaced");
	CancelMovement(halt);
}

bool Ready() {
	if (NativeActions::Available()) return true;
	ScreenReader::Speak(Strings::Current().actionsUnavailable, true);
	return false;
}

namespace {
Position g_orderFrom, g_lastOrder;
bool g_ordered = false;
constexpr uint64_t SweepMs = 500; // how often the floor and the markers left on it are looked at in play
uint64_t g_nextSweep = 0;

// The way the player came into the level, which Ctrl+R walks back to: where
// they first stood in it, and what they came through -- stairs, a waypoint, a
// portal, an area border -- which stands beside that. Looked for at the first
// look in the level, and again while the player is still there and nothing
// has been found. With nothing found the place itself is the way in, so a
// retreat always has somewhere to go.
//
// A hop within the level, a teleport pad of the Arcane Sanctuary, can put the
// player on ground the way in cannot be walked to from (2026-10-02 08:44: the
// waypoint cut off from 25378,5446, past the pads at 25385 and 25396). The
// way onto that ground is the pad hopped onto, kept the same way.
constexpr double ArriveNear = 10; // what the player came through stands this near where they first stood
constexpr double HopNear = 3;     // a pad hopped onto is under the player: a thing no farther off than this
constexpr double HopFar = 20;     // farther than this between two looks is a hop, not a stride...
constexpr uint64_t HopMs = 1000;  // ...when the looks are no farther apart than this
struct Arrival { Position at; Entity way; bool named = false; };
struct WayIn { uint64_t session = 0; int level = 0; Arrival entered, hopped; bool hop = false; Position last; uint64_t lastAt = 0; };
WayIn g_wayIn;
// What the player came through, beside `arrival`: the nearest `kind` within `within`.
void Name(const Lifecycle& state, Arrival& arrival, EntityRadar::Kind kind, double within, const char* what) {
	Scene scene;
	if (!Look(state, scene, true)) return;
	// The level left beats what merely stands near: the stairs back up, not a waypoint beside them.
	const auto back = [&](const Entity& entity) { return state.cameFrom && static_cast<int>(entity.destinationLevel) == state.cameFrom; };
	const Entity* way = nullptr;
	for (const auto& entity : scene.entities) {
		if ((entity.kind != kind && entity.kind != EntityRadar::Kind::Exit) || Distance(entity.position, arrival.at) > within) continue;
		if (!way || back(entity) > back(*way)
			|| (back(entity) == back(*way) && Distance(entity.position, arrival.at) < Distance(way->position, arrival.at))) way = &entity;
	}
	if (!way) return;
	arrival.way = *way;
	arrival.named = true;
	AsyncLog::InfoF(g_context, "[keyboard] %s: %s at %.0f,%.0f, %.0f cells from where the player came in at %.0f,%.0f (level %d, from %d)",
		what, way->name.c_str(), way->position.x, way->position.y, Distance(way->position, arrival.at), arrival.at.x, arrival.at.y, state.level, state.cameFrom);
}
void NoteWayIn(const Lifecycle& state, const Radar::World& world, uint64_t now) {
	if (world.level != state.level) return;
	if (g_wayIn.session != state.session || g_wayIn.level != state.level) {
		g_wayIn = {state.session, state.level, {world.player}};
	} else if (now - g_wayIn.lastAt <= HopMs && Distance(world.player, g_wayIn.last) > HopFar) {
		AsyncLog::InfoF(g_context, "[keyboard] hop from %.0f,%.0f to %.0f,%.0f", g_wayIn.last.x, g_wayIn.last.y, world.player.x, world.player.y);
		g_wayIn.hopped = {world.player};
		g_wayIn.hop = true;
		// A pad taken with any control, not only the act key, is learned (Sent).
		LevelRoute::Pad to;
		auto* pads = LevelMemory::PadsOf(state);
		if (const auto from = pads ? pads->Nearest(g_wayIn.last, LevelRoute::LandNear) : std::nullopt; from && pads->Used(*from, world.player, to))
			AsyncLog::InfoF(g_context, "[keyboard] hop by the pad at %d,%d class %u to the pad at %d,%d", from->x, from->y, from->padClass, to.x, to.y);
	}
	g_wayIn.last = world.player;
	g_wayIn.lastAt = now;
	if (!g_wayIn.entered.named && Distance(world.player, g_wayIn.entered.at) <= ArriveNear)
		Name(state, g_wayIn.entered, EntityRadar::Kind::Exit, ArriveNear, "way in");
	if (g_wayIn.hop && !g_wayIn.hopped.named && Distance(world.player, g_wayIn.hopped.at) <= HopNear)
		Name(state, g_wayIn.hopped, EntityRadar::Kind::Object, HopNear, "way in, hopped onto");
}

// A teleport pad the act key used: the player's being sent is said, and where the pad
// put them is checked against where it was worked out to lead (pad_links.h),
// which is the measure of that working out. 2026-10-02 a pad sent the player
// 0.25 to 0.6 s after the key, and the pads of a pair stood 6 cells apart at the
// least, across a void.
constexpr uint64_t SentWithinMs = 2000; // longer after the use is no teleport
constexpr uint64_t SentGapMs = 250;     // two reads no farther apart than this...
constexpr double SentFar = 4;           // ...and farther apart than this are a pad's jump: running covers 1.4 cells in 0.1 s
struct PadUse { bool active = false; uint64_t session = 0, since = 0, lastAt = 0; int level = 0; LevelRoute::Pad pad; Position last; };
PadUse g_padUse;
void WatchPad(const Lifecycle& state, const Entity& pad, Position player, uint64_t now) {
	g_padUse = {true, state.session, now, now, state.level, LevelMemory::PadOf(pad), player};
}
}

void Sent(const Lifecycle& state, uint64_t now) {
	if (!g_padUse.active) return;
	const auto& pad = g_padUse.pad;
	if (state.session != g_padUse.session || state.level != g_padUse.level || now - g_padUse.since > SentWithinMs) {
		g_padUse.active = false;
		AsyncLog::InfoF(g_context, "[keyboard] pad at %d,%d class %u used, and no teleport seen", pad.x, pad.y, pad.padClass);
		return;
	}
	const auto move = NativeActions::ReadMoveState();
	if (!move.read) return;
	const Position at{move.x / 65536.0, move.y / 65536.0};
	const bool jumped = now - g_padUse.lastAt <= SentGapMs && Distance(at, g_padUse.last) > SentFar;
	g_padUse.last = at;
	g_padUse.lastAt = now;
	if (!jumped) return;
	g_padUse.active = false;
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

void Sweep(const Lifecycle& state, uint64_t now) {
	if (now < g_nextSweep) return;
	g_nextSweep = now + SweepMs;
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	NoteWayIn(state, world, now);
	LevelMemory::ExpireRefusals(world, now);
	// The floor is remembered here too, twice a second in play: what the arrows
	// walk past is known to a later walk.
	(void)LevelMemory::Remember(state, world);
	if (auto* pads = LevelMemory::PadsOf(state); pads && pads->Stood(world.player))
		AsyncLog::InfoF(g_context, "[keyboard] pads stood at: level %d, by %.0f,%.0f", state.level, world.player.x, world.player.y);
	WalkOrders::TakeOffMarkers(state, world, false);
}


namespace {
// The way to a thing the loaded floor does not reach, over what the game has
// shown of the level so far: `ahead` is as far along it as the loaded floor
// goes. False when the remembered map has no way either.
//
// 2026-10-01, the Far Oasis, the walk to the Maggot Lair: from the rooms by
// the lair the loaded floor reached it, 230-odd steps back south and round a
// dune, and the walk turned south; two rooms south the lair's surroundings
// were freed, the room graph's guess led north again, into the dead end under
// the dune, and so on from 13:03 to 13:07 (orders north to y 4355, then south
// to y 4402, over and over). The room graph still leads when the map has no way.
constexpr uint64_t LedLogMs = 3000;     // how often the log says where the map leads
constexpr uint64_t LedPlaceMs = 1000;   // a thing that moves is led to where it was, this long at most
constexpr double LedPlaceDrift = 10;    // and no farther off than this: each new place is a search of the level
uint64_t g_ledLog = 0, g_ledPlaceAt = 0;
bool g_ledGuess = false;
Position g_ledPlace{-1, -1};
bool Led(const Lifecycle& state, const Scene& scene, const Entity& target, int margin, uint64_t now, Position& ahead, size_t& wayCells) {
	const auto* memory = LevelMemory::Remember(state, scene.world);
	if (!memory) return false;
	if (now < g_ledPlaceAt || now - g_ledPlaceAt >= LedPlaceMs || Distance(target.position, g_ledPlace) > LedPlaceDrift) {
		g_ledPlace = target.position;
		g_ledPlaceAt = now;
	}
	const auto way = g_border ? LevelMemory::PlanWay(*memory, scene.world.player, *g_border, scene.world.bodyPattern)
		: LevelMemory::PlanWay(*memory, scene.world.player, g_ledPlace, margin, scene.world.bodyPattern);
	if (!LevelRoute::Ahead(way.path, scene.grid, ahead)) return false;
	wayCells = way.path.size();
	if (now < g_ledLog || now - g_ledLog >= LedLogMs || way.guess != g_ledGuess) {
		g_ledLog = now;
		g_ledGuess = way.guess;
		AsyncLog::InfoF(g_context, "[keyboard] walk: led by the remembered map to %s at %.0f,%.0f: %zu cells from %.0f,%.0f, %s; now to %.0f,%.0f",
			target.name.c_str(), target.position.x, target.position.y, way.path.size(), scene.world.player.x, scene.world.player.y,
			way.guess ? "part of it ground not seen yet" : "all of it seen", ahead.x, ahead.y);
	}
	return true;
}

// One leg of a walk toward a thing, along the route the beacon would ping.
Progress Advance(const Lifecycle& state, const Scene& scene, const Entity& target, double reach, uint64_t now) {
	if (Distance(scene.world.player, target.position) <= reach) return Progress::Arrived;
	const int margin = Margin(target);
	Beacon::Settings settings;
	settings.arrivalDistance = reach;
	// The scanner keeps terrain reachability. A retreat must also steer round
	// monsters standing on that route, using the same route finder on live collision.
	if (g_mode == Mode::Retreat) settings.layer = Radar::Layer::Movement;
	Position destination = target.position;
	const char* toward = "the thing itself";
	Beacon::Route route;
	size_t wayCells = 0;
	double remaining = -1; // the whole walk's steps, for the walker's headway: the route's alone when it gets there
	if (Steps(scene.grid, target.position, margin) < 0 && Led(state, scene, target, margin, now, destination, wayCells)) {
		toward = "the way over the remembered map";
		route = Beacon::FindRoute(scene.world, destination, settings);
		remaining = static_cast<double>(wayCells);
	} else {
		const auto guidance = BeaconNavigation::Prepare(scene.world, target.position, LevelMemory::Rooms(state), nullptr, margin, &scene.grid);
		if (!guidance.available) return Progress::Unreadable;
		if (guidance.hasWaypoint) {
			destination = guidance.waypoint;
			toward = "the way into the next room";
		} else {
			destination = target.position;
		}
		route = Beacon::FindRoute(guidance.world, destination, settings);
		if (guidance.hasWaypoint) remaining = static_cast<double>(route.path.size()) + Distance(destination, target.position);
	}
	if (route.path.empty()) {
		// No cell the character can reach is nearer the place than its own.
		AsyncLog::InfoF(g_context, "[keyboard] walk: no route from %.0f,%.0f to %.0f,%.0f (%s) for %s at %.0f,%.0f",
			scene.world.player.x, scene.world.player.y, destination.x, destination.y,
			toward, target.name.c_str(), target.position.x, target.position.y);
		return Progress::NoRoute;
	}
	auto walking = g_walk;
	walking.layer = settings.layer;
	const auto step = g_walker.Tick(scene.world, route.path, now, walking, remaining);
	if (step.event == AutoWalk::Event::Blocked) {
		static constexpr const char* Stalls[] = {"", "no ground covered", "wandering round one spot", "no nearer"};
		AsyncLog::InfoF(g_context, "[keyboard] walk: blocked, %s, at %.0f,%.0f, last order %.0f,%.0f, %.0f steps left (%s)",
			Stalls[static_cast<int>(step.stall)], scene.world.player.x, scene.world.player.y,
			g_walker.LastOrder().x, g_walker.LastOrder().y, remaining >= 0 ? remaining : static_cast<double>(route.path.size()), toward);
		return Progress::Blocked;
	}
	if (step.event == AutoWalk::Event::Order) {
		if (g_ordered && step.order.x == g_lastOrder.x && step.order.y == g_lastOrder.y && Distance(scene.world.player, g_orderFrom) < 1)
			WalkOrders::LogStall(scene.world, step.order);
		g_ordered = true;
		g_lastOrder = step.order;
		g_orderFrom = scene.world.player;
		if (!WalkOrders::Order(state, scene.world, step.order, now)) return Progress::NotTaken;
	}
	return Progress::Going;
}

// No way on foot to a thing further off than `reach`: the loaded floor does not
// get to it, and the remembered map shows it cut off.
bool NoWay(const Lifecycle& state, const Scene& scene, const Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border = std::nullopt) {
	if (Distance(scene.world.player, target.position) <= reach) return false;
	if (border) {
		const auto* known = LevelMemory::Reached(state, scene.world);
		return known && known->Within({border->minX, border->minY, border->maxX + 1, border->maxY + 1}) == LevelRoute::Reach::Answer::CutOff;
	}
	if (target.kind != EntityRadar::Kind::Room && Steps(scene.grid, target.position, Margin(target)) >= 0) return false;
	return LevelMemory::CutOff(state, scene.world, target);
}

// A walk to an area border heads for its crossing as the beacon does, or for the
// shared edge while none is known: the gap in a palisade is seldom at its middle.
std::optional<LevelRoute::Area> BorderOf(const Lifecycle& state, const Radar::World& world, Entity& target, Mode mode) {
	if (mode != Mode::Walk || !ZoneTransitions::Crosses(target)) return std::nullopt;
	return BeaconService::PlaceBorder(state.player, state.session, state.level, world, target);
}

// ---- walking to the target, and to the nearest thing to use ----

// The character sets out for `heading`, on the way to `goal`.
void Head(const Entity& heading, Mode mode, const char* reason, std::optional<Entity> goal = std::nullopt) {
	End(reason, false);
	const auto* target = TargetService::Held().Get();
	CurrentTarget::Tracked order;
	if (target && CurrentTarget::Same(target->entity, heading)) order.beside = target->beside;
	order.entity = heading;
	g_order = std::move(order);
	g_goal = std::move(goal);
	g_orderedMs = GetTickCount64();
	g_border.reset();
	g_mode = mode;
	g_walker.Start();
	g_nextAct = 0;
	g_walkFromSet = false;
	g_unreadSince = 0;
}

// A walk to `target`, a retreat's too: false when it is not begun. The whole
// way is looked for before the first step. 2026-10-02, the Arcane Sanctuary: a
// walk to a teleport pad across the void ran for four seconds, to eight cells
// from it, and said "No way" there (07:10:06 to 07:10:10).
//
// Where only teleport pads get to it, the walk goes to the first pad of the way
// and stops there, for the act key to use: "the player should still have to stop and
// interact with it with d. but it's fine if the route has to split into legs
// accounting for each pad" (the user, 2026-10-02). The walk key again goes on
// from where the pad put the player. `usePad`: the act key, which beside that pad uses it.
bool SetOut(const Lifecycle& state, const Entity& target, Mode mode, const char* reason, bool usePad = false) {
	Entity leg = target;
	std::optional<LevelRoute::Area> border;
	Scene scene;
	const bool seen = Look(state, scene, false, false, Play::Errand{&target, &target, mode == Mode::Retreat, true});
	if (seen) border = BorderOf(state, scene.world, leg, mode);
	if (seen && NoWay(state, scene, leg, UseReach + HalfFootprint(leg), border)) {
		LevelRoute::Pad pad;
		std::optional<Entity> first;
		if (LevelMemory::PadWay(state, scene.world, leg, pad)) first = LevelMemory::PadThing(state, scene.entities, pad);
		if (!first) {
			End("no way", true);
			AsyncLog::InfoF(g_context, "[keyboard] walk: not begun, no way on foot from %.0f,%.0f to %s at %.0f,%.0f%s",
				scene.world.player.x, scene.world.player.y, target.name.c_str(), leg.position.x, leg.position.y,
				border ? ", no crossing known on its edge" : "");
			ScreenReader::Speak(Format(Strings::Current().walkNoRoute, Play::NameOf(target).c_str()), true);
			return false;
		}
		leg = *first;
		border.reset();
		if (mode == Mode::Explore) mode = Mode::Walk; // to the pad, not into a room
		if (usePad) mode = Distance(scene.world.player, leg.position) <= UseReach + HalfFootprint(leg) ? Mode::Interact : Mode::Walk;
		AsyncLog::InfoF(g_context, "[keyboard] walk: by teleport pad at %d,%d, the first of the way to %s at %.0f,%.0f",
			pad.x, pad.y, target.name.c_str(), target.position.x, target.position.y);
	}
	Head(leg, mode, reason, target);
	g_border = border;
	return true;
}

}

// Unexplored ground is reached by standing in the room, anything else by coming up to it.
void WalkTo(const Lifecycle& state, const Entity target, bool usePad) {
	const bool explore = target.kind == EntityRadar::Kind::Room && target.category == EntityRadar::Category::UnexploredRoom;
	if (!SetOut(state, target, explore ? Mode::Explore : Mode::Walk, "walk to target", usePad)) return;
	AsyncLog::InfoF(g_context, "[keyboard] walk to id=%u at=%.0f,%.0f name=%s", target.id, target.position.x, target.position.y, target.name.c_str());
	TargetService::SayStart(target);
}

void BeginWalk(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.unavailable, true); return; }
	const auto* target = TargetNow(state, scene);
	if (!target) { ScreenReader::Speak(strings.targetMissing, true); return; }
	if (!SayAbsent(*target)) WalkTo(state, target->entity, false);
}

namespace {
bool InTargetRoom(const Lifecycle& state, Position player) {
	const auto* graph = LevelMemory::Rooms(state);
	const size_t room = graph ? NativeRooms::Containing(graph->rooms, player) : NativeRooms::None;
	return room != NativeRooms::None && graph->rooms[room].id == g_target.placeId;
}

// A point past an area border's crossing, the way the walk came to it. The
// crossing is the last cell on this side: the walk stopped there and two steps
// more changed the level (MEASURED 2026-09-28, the Blood Moor from the camp).
Position Beyond(Position player, Position crossing) {
	Position way{crossing.x - player.x, crossing.y - player.y};
	if (std::hypot(way.x, way.y) < 1) way = {crossing.x - g_walkFrom.x, crossing.y - g_walkFrom.y};
	const double length = std::hypot(way.x, way.y);
	if (length < 1) return crossing;
	return {std::round(crossing.x + way.x / length * CrossBy), std::round(crossing.y + way.y / length * CrossBy)};
}
}

// At a level change: a walk to an exit, or one that just crossed into it, goes on across a
// pass-through's border as PassThrough::Relay says.
void CarryWalk(const Lifecycle& state, uint64_t now) {
	const bool walking = g_mode == Mode::Walk && g_target.kind == EntityRadar::Kind::Exit;
	const bool crossed = !g_walkOn.since && g_walkOn.session == state.session && g_walkOn.level == state.cameFrom;
	const uint32_t destination = walking ? g_target.destinationLevel : crossed ? g_walkOn.destination : 0;
	g_walkOn = {};
	if (!destination || !state.cameFrom || !state.level) return;
	const auto from = static_cast<uint32_t>(state.cameFrom), to = static_cast<uint32_t>(state.level);
	bool across = false;
	if (std::vector<NativeLevelAreas::Area> areas; NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas))
		for (const auto& crossing : LevelAreas::Neighbours(areas, to)) across = across || crossing.level == from;
	if (const uint32_t onward = PassThrough::Relay(from, to, destination, across)) g_walkOn = {state.session, state.level, onward, now};
}

// The carried walk sets out again once the exit it goes on to is read on this level.
void WalkOn(const Lifecycle& state, uint64_t now) {
	if (!g_walkOn.since || now < g_nextAct) return;
	if (g_walkOn.session != state.session || g_walkOn.level != state.level || g_mode != Mode::Idle
		|| now - g_walkOn.since > WalkOnWaitMs) {
		AsyncLog::InfoF(g_context, "[keyboard] walk on: given up on level %d", state.level);
		if (g_walkOn.session == state.session && g_walkOn.level == state.level && g_mode == Mode::Idle)
			ScreenReader::Tell(Format(Strings::Current().walkNoRoute, NativeEntities::LevelName(g_walkOn.destination).c_str()), {"way on", {0}});
		g_walkOn = {};
		return;
	}
	g_nextAct = now + ActMs;
	Scene scene;
	if (!Look(state, scene, true, true)) return;
	const auto way = std::find_if(scene.entities.begin(), scene.entities.end(), [](const Entity& entity) {
		return entity.kind == EntityRadar::Kind::Exit && entity.category == EntityRadar::Category::Exit
			&& entity.unit == Entity::NoUnit && entity.destinationLevel == g_walkOn.destination; });
	if (way == scene.entities.end()) return;
	const Entity target = *way;
	g_walkOn = {};
	if (!TargetService::Held().Get()) TargetService::Choose(target, CurrentTarget::Source::Route, state.level);
	if (!SetOut(state, target, Mode::Walk, "walk on")) return;
	AsyncLog::InfoF(g_context, "[keyboard] walk on to id=%u at=%.0f,%.0f name=%s", target.id, target.position.x, target.position.y,
		target.name.c_str());
	ScreenReader::Tell(Play::NameOf(target), {"way on", {0}});
}

namespace {
// A walk the game refused plans again round the cells blamed (WalkObstacles::Refusals),
// a few times; false when it is to be said blocked.
bool Reroute(const Scene& scene, uint64_t now) {
	if (g_reroutes >= MaxReroutes || !g_walker.Ordered()) return false;
	const auto order = g_walker.LastOrder();
	const size_t added = LevelMemory::NoteRefusal(scene.world, order, now);
	AsyncLog::InfoF(g_context, "[keyboard] walk: refused toward %.0f,%.0f from %.0f,%.0f: %zu cells newly shut (%zu kept), %s",
		order.x, order.y, scene.world.player.x, scene.world.player.y, added, LevelMemory::Refusals(),
		added ? "planning again" : "nothing new to plan round");
	if (!added) return false;
	++g_reroutes;
	g_walker.Start();
	return true;
}

// When a way out was last used (WarpGuard).
std::atomic<uint64_t> g_warpUsedMs{0};
// A way that takes the player elsewhere: a portal, stairs, a passage; a waypoint only opens its menu.
bool Warps(const Entity& target) {
	return target.kind == EntityRadar::Kind::Exit && target.category != EntityRadar::Category::Waypoint;
}
bool WarpBusy(const Lifecycle& state, const Entity& target, uint64_t now) {
	return Warps(target) && WarpGuard::Busy(now, g_warpUsedMs.load(), state.levelChangedMs);
}
void SayRefused(const Entity& target) {
	ScreenReader::Speak(Format(Strings::Current().outcomeRefused, Play::NameOf(target).c_str()), true);
}
// The game's use of what was walked to; what comes of it is ActWatch's to tell. A second way out while
// the first is being taken is not sent.
void UseTarget(const Lifecycle& state, uint64_t now) {
	if (!CurrentTarget::Usable(g_target)) return;
	if (WarpBusy(state, g_target, now)) {
		AsyncLog::InfoF(g_context, "[keyboard] %s not used: a way out is still being taken", g_target.name.c_str());
		SayRefused(g_target);
		return;
	}
	if (Warps(g_target)) g_warpUsedMs = now;
	const bool holding = HandNotice::Holding(g_context);
	if (!NativeActions::Interact(static_cast<Unit>(g_target.unit), g_target.id)) ScreenReader::Speak(Strings::Current().actionsUnavailable, true);
	// The game takes no click with an item in hand: that is the answer, and "Refused" would cut it off.
	else if (holding) HandNotice::Say(g_context, true, "on use");
	else ActWatch::Start(state, g_target, now);
}

// What a walk come to its end leaves for the act key: a place reached is done with, and a teleport pad or
// the way out a retreat went to is there to be taken, in place of what was chosen before it.
void Settle(const Lifecycle& state, bool retreat) {
	const bool takes = g_target.padClass || (retreat && (CurrentTarget::Usable(g_target) || ZoneTransitions::Crosses(g_target)));
	if (takes && CurrentTarget::ArrivalTakesOver(TargetService::Held().Get(), g_goal, g_orderedMs))
		TargetService::Choose(g_target, CurrentTarget::Source::Use, state.level);
	else if (!retreat && CurrentTarget::DoneOnArrival(g_target)) TargetService::Finish(g_target, "reached");
}
// The world cannot be read: for a moment a walk goes on as it was ordered, then it is over.
void Unread(uint64_t now) {
	if (!g_unreadSince) g_unreadSince = now;
	if (now - g_unreadSince < UnreadMs) return;
	End("the world cannot be read", true);
	ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
}
}

std::optional<Entity> Walk(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	Scene scene;
	// All but exploring look as far as the scanner does.
	if (!Look(state, scene, g_target.kind == EntityRadar::Kind::Exit, g_mode != Mode::Explore,
		Play::Errand{&g_target, g_goal ? &*g_goal : nullptr, g_mode == Mode::Retreat})) { Unread(now); return std::nullopt; }
	const std::string name = Play::NameOf(g_target);
	CurrentTarget::Observe(g_order, ReadingOf(state, scene, &g_target, true));
	if (g_order.loss != CurrentTarget::Loss::None || !g_order.placed) {
		if (g_mode != Mode::Retreat) {
			End("target gone", true);
			if (g_order.loss != CurrentTarget::Loss::None) TargetService::Finish(g_target, "lost on the way, and said so");
			ScreenReader::Speak(g_order.placed ? TargetService::LossText(g_order.loss, name)
				: Format(strings.targetOutOfReach, name.c_str()), true);
			return std::nullopt;
		}
		// A portal closes: where it stood is still the way in.
		AsyncLog::InfoF(g_context, "[keyboard] retreat: %s is gone, on to where it was, %.0f,%.0f", name.c_str(), g_target.position.x, g_target.position.y);
		g_target.unit = Entity::NoUnit;
		g_order.loss = CurrentTarget::Loss::None;
	}
	if (g_mode == Mode::Approach && CombatTarget::OnScreen(scene.world.player, g_target.position)
		&& Steps(scene.grid, g_target.position, Margin(g_target)) >= 0) {
		End("the enemy is in view", false);
		return g_target;
	}
	g_border = BorderOf(state, scene.world, g_target, g_mode);
	if (!g_walkFromSet) { g_walkFrom = scene.world.player; g_walkFromSet = true; }
	const double reach = UseReach + HalfFootprint(g_target);
	if (g_mode == Mode::Explore && InTargetRoom(state, scene.world.player)) {
		End("explored", true);
		TargetService::Finish(g_target, "reached");
		ScreenReader::Speak(Format(strings.beaconArrived, name.c_str()), true);
		return std::nullopt;
	}
	// Cut off, as the map now shows: said here, not from the edge nearest the thing.
	if (g_mode != Mode::Interact && NoWay(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, g_border)) {
		AsyncLog::InfoF(g_context, "[keyboard] walk: no way on foot from %.0f,%.0f to %s at %.0f,%.0f",
			scene.world.player.x, scene.world.player.y, name.c_str(), g_target.position.x, g_target.position.y);
		End("no way", true);
		ScreenReader::Speak(Format(strings.walkNoRoute, name.c_str()), true);
		return std::nullopt;
	}
	const Progress progress = Advance(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, now);
	if (progress != Progress::Unreadable) g_unreadSince = 0;
	switch (progress) {
	case Progress::Arrived:
		if (g_mode == Mode::Interact && CurrentTarget::Usable(g_target)) {
			AsyncLog::InfoF(g_context, "[keyboard] use id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
			End("used", false);
			if (g_target.padClass) WatchPad(state, g_target, scene.world.player, now);
			UseTarget(state, now);
		} else if (g_mode == Mode::Walk && g_target.kind == EntityRadar::Kind::Exit) {
			// An exit is taken, not stood beside: stairs or a doorway are used as
			// the act key uses them; an area border is walked on across. The area's name
			// is the arrival, so none is said here.
			End("arrived", false);
			// Into a level only passed through the walk goes on, to its gate: nothing is arrived at yet.
			const uint32_t onward = PassThrough::Onward(g_target.destinationLevel);
			if (g_target.unit == Entity::NoUnit && onward && onward != static_cast<uint32_t>(state.level))
				g_walkOn = {state.session, state.level, g_target.destinationLevel, 0};
			if (g_target.unit != Entity::NoUnit) {
				AsyncLog::InfoF(g_context, "[keyboard] take exit id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
				UseTarget(state, now);
			} else {
				const Position beyond = Beyond(scene.world.player, g_target.position);
				AsyncLog::InfoF(g_context, "[keyboard] cross into %s: on to %.0f,%.0f", name.c_str(), beyond.x, beyond.y);
				if (NativeActions::MoveTo(beyond, WalkOrders::Runs())) ActWatch::Start(state, g_target, now);
				else ScreenReader::Speak(strings.actionsUnavailable, true);
			}
		} else if (g_mode == Mode::Retreat && RetreatWay()) {
			// Which way to go on, to take the way out at once when chased (a tester, 2026-11-21).
			// An area border's crossing is its last cell on this side: said is the way past it.
			End("arrived", true);
			Entity way = g_target;
			if (way.unit == Entity::NoUnit && ZoneTransitions::Crosses(way)) way.position = Beyond(scene.world.player, way.position);
			const std::string said = Describe(scene.world, way, -1);
			AsyncLog::InfoF(g_context, "[keyboard] retreat arrived at %.0f,%.0f: %s", scene.world.player.x, scene.world.player.y, said.c_str());
			ScreenReader::Speak(Format(strings.beaconArrived, said.c_str()), true);
			Settle(state, true);
		} else {
			const bool retreat = g_mode == Mode::Retreat;
			End("arrived", true);
			ScreenReader::Speak(Format(strings.beaconArrived, name.c_str()), true);
			Settle(state, retreat);
		}
		break;
	case Progress::Blocked:
		if (Reroute(scene, now)) break;
		if (g_mode == Mode::Explore) {
			// This room cannot be got into from here; the next ask tries another.
			g_refused.push_back(g_target.placeId);
			AsyncLog::InfoF(g_context, "[keyboard] explore: gave up on room %llu", static_cast<unsigned long long>(g_target.placeId));
		}
		End("blocked", true);
		ScreenReader::Speak(Format(strings.walkBlocked, name.c_str()), true);
		break;
	case Progress::NoRoute:
		End("no route", true);
		ScreenReader::Speak(Format(strings.walkNoRoute, name.c_str()), true);
		break;
	case Progress::NotTaken:
		End("the game takes no orders", false);
		ScreenReader::Speak(strings.actionsUnavailable, true);
		break;
	case Progress::Unreadable: Unread(now); break;
	case Progress::Going:      break;
	}
	return std::nullopt;
}

// ---- the act key ----

void Use(const Lifecycle& state, const Entity target, bool reachable) {
	if (WarpBusy(state, target, GetTickCount64())) {
		AsyncLog::InfoF(g_context, "[keyboard] use: %s left alone, a way out is still being taken", target.name.c_str());
		if (!ActWatch::Owes()) SayRefused(target); // else the first use's answer is still to come, for both
		return;
	}
	if (reachable) Head(target, Mode::Interact, "use", target);
	else if (!SetOut(state, target, Mode::Interact, "use target", true)) return;
	AsyncLog::InfoF(g_context, "[keyboard] use: %s id=%u unit=%u name=%s", reachable ? "the nearest," : "the target,", target.id, target.unit, target.name.c_str());
	// By way of a teleport pad this press only goes there.
	TargetService::SayStart(target);
}

void Approach(const Lifecycle& state, const Entity enemy) {
	if (!SetOut(state, enemy, Mode::Approach, "enemy to strike", true)) return;
	AsyncLog::InfoF(g_context, "[keyboard] strike: walking to id=%u at=%.0f,%.0f name=%s", enemy.id, enemy.position.x, enemy.position.y, enemy.name.c_str());
	TargetService::SayStart(enemy);
}

namespace {
// ---- retreating ----

// Ctrl+R: back to the way the player came into the level, walked as a walk to
// what the scanner named is walked, and no further: room to drink and heal,
// not a way out of the fight worked out from the monsters. 2026-10-02, the
// Arcane Sanctuary, come into by its waypoint: Ctrl+R said "No way out found"
// and Shift+R "The way back is not known" with the waypoint on the scanner's
// list, and Alt+R said "Retreating to passage" where the player stood. The
// user: "collapse retreat to control+r autowalks immediately to the way the
// player entered from. everything else is dangerous and failure prone."
constexpr uint32_t PlaceOnly = 0xFFFFFFFF; // the id of a way in that is a place alone: no unit has it
// An arrival as a place to walk to.
Entity Target(const Arrival& arrival) {
	Entity target = arrival.way;
	if (arrival.named && target.unit == Entity::NoUnit) {
		// An area border: back to where it was crossed, ground the player has
		// walked, not to wherever along it the scanner would put it from here.
		target.id = PlaceOnly;
		target.placeId = 0;
	}
	if (!arrival.named) {
		target = {};
		target.id = PlaceOnly;
		target.kind = EntityRadar::Kind::Exit;
		target.category = EntityRadar::Category::Exit;
		target.position = arrival.at;
		target.name = Strings::Current().retreatEntrance;
	}
	return target;
}
}

void BeginRetreat(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	if (g_wayIn.session != state.session || g_wayIn.level != state.level) {
		// Not looked at yet in this level: the world could not be read.
		ScreenReader::Speak(strings.terrainUnavailable, true);
		return;
	}
	Entity target = Target(g_wayIn.entered);
	const char* how = g_wayIn.entered.named ? "what the player came in by" : "where the player came in, nothing found there";
	// Past a hop the way in may be cut off on foot, with no pad known to lead
	// back: then the way onto this ground is the way back.
	LevelRoute::Pad pad;
	if (Scene scene; g_wayIn.hop && Look(state, scene, false) && NoWay(state, scene, target, UseReach + HalfFootprint(target))
		&& !LevelMemory::PadWay(state, scene.world, target, pad)) {
		AsyncLog::InfoF(g_context, "[keyboard] retreat: no way on foot from %.0f,%.0f to %s at %.0f,%.0f, the way in; to the way onto this ground",
			scene.world.player.x, scene.world.player.y, target.name.c_str(), target.position.x, target.position.y);
		target = Target(g_wayIn.hopped);
		how = g_wayIn.hopped.named ? "what the player hopped onto" : "where the player hopped onto, nothing found there";
	}
	if (!SetOut(state, target, Mode::Retreat, "retreat")) return;
	AsyncLog::InfoF(g_context, "[keyboard] retreat to %s at %.0f,%.0f, %s", target.name.c_str(), target.position.x, target.position.y, how);
	ScreenReader::Speak(Format(strings.retreatTo, Play::NameOf(target).c_str()), true);
}

Mode CurrentMode() { return g_mode; }

void StartFight() {
	g_mode = Mode::Fight;
	g_nextAct = 0;
}

bool Due(uint64_t now) {
	if (g_mode == Mode::Idle || now < g_nextAct) return false;
	g_nextAct = now + ActMs;
	return true;
}

void EnterLevel() {
	g_refused.clear();
	WalkOrders::EnterLevel();
	// Where a new level is first stood in is the way in: looked at the first moment in play.
	g_nextSweep = 0;
	g_padUse.active = false;
}

void ForgetWarp() { g_warpUsedMs = 0; }

void Register(const D2RL::PluginContext* context) { g_context = context; }

void CancelAfterFault(bool halt) noexcept {
	CancelMovement(halt);
	g_padUse.active = false;
}

void Reset() {
	g_refused.clear();
	g_wayIn = {};
	g_context = nullptr;
}
}
