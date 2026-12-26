#include "movement_service.h"

#include "async_log.h"
#include "auto_walk.h"
#include "beacon.h"
#include "beacon_navigation.h"
#include "beacon_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "detour_service.h"
#include "explore_goal.h"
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
#include "room_graph.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "terrain_service.h"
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

enum class Progress { Going, Arrived, Blocked, NoRoute, Unreadable };

// Policy, not game constants. Distances are collision subtiles.
constexpr uint64_t ActMs = 200;       // how often a walk, a fight or a retreat looks again
constexpr double UseRange = 20;       // how far D looks for something to use, in walking steps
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
std::atomic<bool> g_itemsApart{true};      // Ctrl+S items-apart: comma and full stop step through dropped items alone
Position g_walkFrom;        // where a walk to the target began
bool g_walkFromSet = false;
AutoWalk::Walker g_walker;
AutoWalk::Settings g_walk;
constexpr int MaxReroutes = 3; // Policy: how often a refused walk plans again before it is said to be blocked
int g_reroutes = 0;
std::vector<uint64_t> g_refused; // rooms an exploring walk gave up on, this level
uint64_t g_nextAct = 0;
}

bool ItemsApart() { return g_itemsApart.load(); }
void SetItemsApart(bool on) { g_itemsApart = on; }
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
	CancelMovement(halt);
}

bool Ready() {
	if (NativeActions::Available()) return true;
	ScreenReader::Speak(Strings::Current().actionsUnavailable, true);
	return false;
}

namespace {
// Log only, no change to the walk: an order the character did not move on is
// given again unchanged, and the game's own flags of each cell on the straight
// line to it are logged, to find what the game will not walk that our map
// calls open (2026-09-28: 5791,4784 refused three times from 5807,4783 in the camp).
Position g_orderFrom, g_lastOrder;
bool g_ordered = false;
void LogStall(const Radar::World& world, Position order) {
	const double length = Distance(world.player, order);
	std::string cells;
	int lastX = 0, lastY = 0, listed = 0;
	for (double along = 0; length >= 1 && along <= length && listed < 24; along += 0.5) {
		const int x = static_cast<int>(std::lround(world.player.x + (order.x - world.player.x) * along / length));
		const int y = static_cast<int>(std::lround(world.player.y + (order.y - world.player.y) * along / length));
		if (listed && x == lastX && y == lastY) continue;
		lastX = x;
		lastY = y;
		++listed;
		uint16_t flags = 0;
		const auto state = world.Cell(x, y, Radar::Layer::Movement, &flags);
		char cell[40];
		std::snprintf(cell, sizeof(cell), " %d,%d=%04X/%d", x, y, flags, static_cast<int>(state));
		cells += cell;
	}
	AsyncLog::InfoF(g_context, "[keyboard] walk: no move on %.0f,%.0f from %.0f,%.0f, mask %04X; on the way:%s",
		order.x, order.y, world.player.x, world.player.y, world.walkingMask, cells.c_str());
}

// Every order to walk goes through here. One given again from where it was
// first given, more than a second on, the character not having moved, is
// logged once a place with the character's own state and the game's cells
// around it: 2026-09-28 the character stood at 7580,13196 for 90 seconds and
// the game refused every order, the arrows' and the mouse's, and the log
// could not say why (mode, path, or the floor under it).
Position g_moveOrder{-1, -1}, g_moveFrom{-1, -1}, g_stuckAt{-1, -1};
uint64_t g_moveSince = 0;
void LogStuck(const Radar::World& world, Position order) {
	const auto state = NativeActions::ReadMoveState();
	std::string rows;
	const int px = static_cast<int>(world.player.x), py = static_cast<int>(world.player.y);
	for (int dy = -2; dy <= 2; ++dy) {
		if (dy > -2) rows += " |";
		for (int dx = -2; dx <= 2; ++dx) {
			uint16_t flags = 0;
			const auto cell = world.Cell(px + dx, py + dy, Radar::Layer::Movement, &flags);
			char text[16];
			std::snprintf(text, sizeof(text), " %04X/%d", flags, static_cast<int>(cell));
			rows += text;
		}
	}
	AsyncLog::InfoF(g_context, "[keyboard] stuck: no move for %llu ms at %d,%d, ordered to %.0f,%.0f; read=%u mode=%u path_type=%u"
		" position_raw=%08X,%08X pattern=%d mask %04X; cells x-2..x+2, rows y-2..y+2:%s",
		static_cast<unsigned long long>(StuckMs), px, py, order.x, order.y, state.read ? 1u : 0u, state.mode, state.pathType,
		state.x, state.y, world.bodyPattern, world.walkingMask, rows.c_str());
}
// Markers left on the game's own map where no unit stands any more
// (radar.h LeftMarkers) are taken off it, a cell at a time, with the game's
// own single-cell reset. 2026-09-29, the Blood Moor: two player stamps beside
// the character and a shrine on the third side refused every first step until
// Save and Exit. 2026-09-30, the Catacombs: three more a cell ahead of the
// character, each with an arm or two already gone, so the first remedy, which
// wanted a whole cross, took none of them off; a marker with nothing round it
// at 22570,9623; and a doorway walked through at 11:48:00 that no route
// passed eighteen seconds later. The user, 2026-10-01: the mod leaves them,
// something in how it orders the character to move; which call is not measured.
//
// Away from the character they are taken off twice a second in play. On the
// eight cells round it only once the game has refused a move, or the arrows
// find no step: a live stamp can sit a cell off the character, and only a
// refusal shows that one there is in the way. The reset reaches a cell only
// through the character's room and the rooms beside it, so a marker farther
// off does not come off yet: that is said once, and it is tried again when the
// character has come some way from where it was tried.
constexpr uint64_t SweepMs = 500;
constexpr double RetryAfter = 20; // cells walked before a marker that stayed is tried again
uint64_t g_nextSweep = 0;
struct Kept { int x = 0, y = 0; Position from; }; // would not come off, tried from there
std::vector<Kept> g_kept;
}

void TakeOffMarkers(const Lifecycle& state, const Radar::World& world, bool beside) {
	const auto known = [](const Radar::LeftMarker& marker) {
		return std::find_if(g_kept.begin(), g_kept.end(), [&](const Kept& other) { return other.x == marker.x && other.y == marker.y; });
	};
	const auto kept = [&](const Radar::LeftMarker& marker) {
		const auto found = known(marker);
		return found != g_kept.end() && Distance(world.player, found->from) < RetryAfter;
	};
	// The cells are looked at first, with no unit known: nearly always there is
	// nothing, and the units of the whole level are not read for nothing.
	std::vector<Position> units;
	auto left = Radar::LeftMarkers(world, units, beside);
	std::erase_if(left, kept);
	if (left.empty()) return;
	std::vector<Entity> entities;
	// Every loaded room of the level: without the units a live one's marker cannot be told from a left one.
	if (!NativeEntities::Read(state.player, state.session, entities, false, false, true)) return;
	for (const auto& entity : entities)
		if (entity.unit == static_cast<uint8_t>(Unit::Player) || entity.unit == static_cast<uint8_t>(Unit::Monster)) units.push_back(entity.position);
	left = Radar::LeftMarkers(world, units, beside);
	std::erase_if(left, kept);
	// With other players in the game, or a roster that cannot be read, a
	// stamp away from the character may be a player's whose unit was not read:
	// only a bare marker is taken off then, and a stamp after a refused move.
	std::vector<CorpseMemory::Owner> roster;
	const bool alone = NativeEntities::ReadRosterCorpses(state.player, roster)
		&& std::none_of(roster.begin(), roster.end(), [&](const CorpseMemory::Owner& owner) { return owner.id != state.player; });
	if (!alone && !beside) std::erase_if(left, [](const Radar::LeftMarker& marker) { return (marker.flags & 0x80) != 0; });
	if (left.empty()) return;
	for (const auto& marker : left)
		for (const auto& cell : Radar::MarkerCells(world, marker)) (void)NativeWorld::ClearCell(cell.x, cell.y, cell.mask);
	// The map is read again: only that shows what came off.
	Radar::World after;
	const bool read = NativeWorld::Read(state.player, state.session, state.level, after);
	for (const auto& marker : left) {
		uint16_t now = marker.flags;
		const bool gone = read && after.Cell(marker.x, marker.y, Radar::Layer::Movement, &now) != Radar::State::Unknown && !(now & 0x1000);
		const auto before = known(marker);
		// One that stayed is said once; when it comes off at a later try, that is said too.
		if (gone || before == g_kept.end())
			AsyncLog::InfoF(g_context, "[keyboard] marker left at %d,%d (%04X, %s), %.0f cells from the character%s: %s",
				marker.x, marker.y, marker.flags, marker.flags & 0x80 ? "a player stamp" : "bare",
				Distance(world.player, {static_cast<double>(marker.x), static_cast<double>(marker.y)}),
				beside ? ", looked for after a step the character could not take" : "", gone ? "taken off" : "NOT taken off");
		if (gone) { if (before != g_kept.end()) g_kept.erase(before); }
		else if (before != g_kept.end()) before->from = world.player;
		else g_kept.push_back({marker.x, marker.y, world.player});
	}
}

namespace {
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
		// A pad taken with any control, not only D, is learned (Sent).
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

// A teleport pad D used: the player's being sent is said, and where the pad
// put them is checked against where it was worked out to lead (pad_links.h),
// which is the measure of that working out. 2026-10-02 a pad sent the player
// 0.25 to 0.6 s after D, and the pads of a pair stood 6 cells apart at the
// least, across a void.
constexpr uint64_t SentWithinMs = 2000; // longer after D is no teleport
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
	TakeOffMarkers(state, world, false);
}

namespace {
// The order is "refused" while it is given again and again from the same
// cell: a second tap of the same arrow, seconds after the first, is not that.
// A walk gives a far order again only when it has stalled (AutoWalk stallMs,
// 1200), so the gap that still counts as "again and again" is longer than that.
constexpr uint64_t OrderGapMs = 2000;
static_assert(OrderGapMs > AutoWalk::Settings{}.stallMs, "a stalled walk's repeated order must still count as the same refusal");
uint64_t g_moveLast = 0;
}

void Order(const Lifecycle& state, const Radar::World& world, Position order, uint64_t now) {
	if (order.x != g_moveOrder.x || order.y != g_moveOrder.y || Distance(world.player, g_moveFrom) >= 1
		|| now - g_moveLast > OrderGapMs) {
		g_moveOrder = order;
		g_moveFrom = world.player;
		g_moveSince = now;
	} else if (now - g_moveSince >= StuckMs) {
		// Logged once a place; the markers are looked for again every second it lasts.
		if (Distance(world.player, g_stuckAt) >= 1) {
			g_stuckAt = world.player;
			LogStuck(world, order);
		}
		g_moveSince = now;
		TakeOffMarkers(state, world, true);
	}
	g_moveLast = now;
	(void)NativeActions::MoveTo(order);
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
			LogStall(scene.world, step.order);
		g_ordered = true;
		g_lastOrder = step.order;
		g_orderFrom = scene.world.player;
		Order(state, scene.world, step.order, now);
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
}

// A walk to `target`, a retreat's too: false when it is not begun. The whole
// way is looked for before the first step. 2026-10-02, the Arcane Sanctuary: a
// walk to a teleport pad across the void ran for four seconds, to eight cells
// from it, and said "No way" there (07:10:06 to 07:10:10).
//
// Where only teleport pads get to it, the walk goes to the first pad of the way
// and stops there, for D to use: "the player should still have to stop and
// interact with it with d. but it's fine if the route has to split into legs
// accounting for each pad" (the user, 2026-10-02). The walk key again goes on
// from where the pad put the player. `usePad`: D, which beside that pad uses it.
bool SetOut(const Lifecycle& state, const Entity& target, Mode mode, const char* reason, bool usePad = false) {
	Entity leg = target;
	std::optional<LevelRoute::Area> border;
	Scene scene;
	const bool seen = Look(state, scene, false, false, true);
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
			ScreenReader::Speak(Format(Strings::Current().walkNoRoute, target.name.c_str()), true);
			return false;
		}
		leg = *first;
		border.reset();
		if (usePad) mode = Distance(scene.world.player, leg.position) <= UseReach + HalfFootprint(leg) ? Mode::Interact : Mode::Walk;
		AsyncLog::InfoF(g_context, "[keyboard] walk: by teleport pad at %d,%d, the first of the way to %s at %.0f,%.0f",
			pad.x, pad.y, target.name.c_str(), target.position.x, target.position.y);
	}
	Head(leg, mode, reason, target);
	g_border = border;
	return true;
}

void WalkTo(const Lifecycle& state, const Entity target, bool usePad) {
	if (!SetOut(state, target, Mode::Walk, "walk to target", usePad)) return;
	AsyncLog::InfoF(g_context, "[keyboard] walk to id=%u at=%.0f,%.0f name=%s", target.id, target.position.x, target.position.y, target.name.c_str());
	ScreenReader::Speak(Format(Strings::Current().walkTo, target.name.c_str()), true);
}
}

void BeginWalk(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.unavailable, true); return; }
	const auto* target = TargetNow(state, scene);
	if (!target) { ScreenReader::Speak(strings.walkNothing, true); return; }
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
	ScreenReader::Tell(Format(Strings::Current().walkTo, target.name.c_str()), {"way on", {0}});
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

// When D last used a way out (WarpGuard).
std::atomic<uint64_t> g_warpUsedMs{0};
// A way that takes the player elsewhere: a portal, stairs, a passage; a waypoint only opens its menu.
bool Warps(const Entity& target) {
	return target.kind == EntityRadar::Kind::Exit && target.category != EntityRadar::Category::Waypoint;
}
bool WarpBusy(const Lifecycle& state, const Entity& target, uint64_t now) {
	return Warps(target) && WarpGuard::Busy(now, g_warpUsedMs.load(), state.levelChangedMs);
}
// The game's use of what was walked to, which is then done with; a second way out while the first
// is being taken is not sent.
void UseTarget(const Lifecycle& state, uint64_t now) {
	if (!CurrentTarget::Usable(g_target)) return;
	if (WarpBusy(state, g_target, now)) {
		AsyncLog::InfoF(g_context, "[keyboard] %s not used: a way out is still being taken", g_target.name.c_str());
		return;
	}
	if (Warps(g_target)) g_warpUsedMs = now;
	if (NativeActions::Interact(static_cast<Unit>(g_target.unit), g_target.id)) TargetService::Finish(g_target, "used");
}

// What a walk come to its end leaves for D: a place reached is done with, and a teleport pad or
// the way out a retreat went to is there to be taken, in place of what was chosen before it.
void Settle(const Lifecycle& state, bool retreat) {
	const bool takes = g_target.padClass || (retreat && (CurrentTarget::Usable(g_target) || ZoneTransitions::Crosses(g_target)));
	if (takes && CurrentTarget::ArrivalTakesOver(TargetService::Held().Get(), g_goal, g_orderedMs))
		TargetService::Choose(g_target, CurrentTarget::Source::Use, state.level);
	else if (!retreat && CurrentTarget::DoneOnArrival(g_target)) TargetService::Finish(g_target, "reached");
}
}

void Walk(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	Scene scene;
	// All but exploring look as far as the scanner does.
	if (!Look(state, scene, g_target.kind == EntityRadar::Kind::Exit, g_mode != Mode::Explore, true)) return;
	const std::string name = g_target.name;
	CurrentTarget::Observe(g_order, ReadingOf(state, scene, &g_target, true));
	if (g_order.loss != CurrentTarget::Loss::None || !g_order.placed) {
		if (g_mode != Mode::Retreat) {
			End("target gone", true);
			if (g_order.loss != CurrentTarget::Loss::None) TargetService::Finish(g_target, "lost on the way, and said so");
			ScreenReader::Speak(g_order.placed ? TargetService::LossText(g_order.loss, name)
				: Format(strings.targetOutOfReach, name.c_str()), true);
			return;
		}
		// A portal closes: where it stood is still the way in.
		AsyncLog::InfoF(g_context, "[keyboard] retreat: %s is gone, on to where it was, %.0f,%.0f", name.c_str(), g_target.position.x, g_target.position.y);
		g_target.unit = Entity::NoUnit;
		g_order.loss = CurrentTarget::Loss::None;
	}
	g_border = BorderOf(state, scene.world, g_target, g_mode);
	if (!g_walkFromSet) { g_walkFrom = scene.world.player; g_walkFromSet = true; }
	const double reach = UseReach + HalfFootprint(g_target);
	if (g_mode == Mode::Explore && InTargetRoom(state, scene.world.player)) {
		End("explored", true);
		TargetService::Finish(g_target, "reached");
		ScreenReader::Speak(strings.exploreArrived, true);
		return;
	}
	// Cut off, as the map now shows: said here, not from the edge nearest the thing.
	if (g_mode != Mode::Interact && NoWay(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, g_border)) {
		AsyncLog::InfoF(g_context, "[keyboard] walk: no way on foot from %.0f,%.0f to %s at %.0f,%.0f",
			scene.world.player.x, scene.world.player.y, name.c_str(), g_target.position.x, g_target.position.y);
		End("no way", true);
		ScreenReader::Speak(Format(strings.walkNoRoute, name.c_str()), true);
		return;
	}
	switch (Advance(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, now)) {
	case Progress::Arrived:
		if (g_mode == Mode::Interact && CurrentTarget::Usable(g_target)) {
			AsyncLog::InfoF(g_context, "[keyboard] use id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
			End("used", false);
			if (HandNotice::Holding(g_context)) HandNotice::Say(g_context, true, "on use");
			if (g_target.padClass) WatchPad(state, g_target, scene.world.player, now);
			UseTarget(state, now);
		} else if (g_mode == Mode::Walk && g_target.kind == EntityRadar::Kind::Exit) {
			// An exit is taken, not stood beside: stairs or a doorway are used as
			// D uses them; an area border is walked on across.
			End("arrived", false);
			// Into a level only passed through the walk goes on, to its gate: nothing is arrived at yet.
			const uint32_t onward = PassThrough::Onward(g_target.destinationLevel);
			if (g_target.unit == Entity::NoUnit && onward && onward != static_cast<uint32_t>(state.level))
				g_walkOn = {state.session, state.level, g_target.destinationLevel, 0};
			else ScreenReader::Speak(Format(strings.beaconArrived, name.c_str()), true);
			if (g_target.unit != Entity::NoUnit) {
				AsyncLog::InfoF(g_context, "[keyboard] take exit id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
				UseTarget(state, now);
			} else {
				const Position beyond = Beyond(scene.world.player, g_target.position);
				AsyncLog::InfoF(g_context, "[keyboard] cross into %s: on to %.0f,%.0f", name.c_str(), beyond.x, beyond.y);
				(void)NativeActions::MoveTo(beyond);
				TargetService::Finish(g_target, "crossed");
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
	case Progress::Going:
	case Progress::Unreadable:
		break;
	}
}

namespace {
// ---- choosing by list, and what D does ----

// Comma and full stop: the items on the ground on screen, nearest on foot
// first. The one chosen is what the next D picks up, in place of whatever is
// nearest (the user, 2026-09-28: "I can't specifically target items I want").
// Every object counts here too -- chests, urns, dead bodies, shrines, levers,
// doors, the stash -- and a player's corpse (the user, 2026-09-28), on screen
// as Tab's monsters are. [ and ] step through the NPCs on screen the same way,
// for D to talk to the one chosen when other things stand closer
// (the user, 2026-09-28). With Shift they step through the objects alone, and
// `items-apart` leaves them the items alone without it (a tester and the user, 2026-11-24).
}

void StepPick(const Lifecycle& state, int delta, Picks wanted) {
	const auto& strings = Strings::Current();
	const bool npcs = wanted == Picks::Npcs;
	const std::string none = npcs ? Format(strings.surveyEmpty, strings.surveyCategories[3])
		: wanted == Picks::Items ? Format(strings.surveyEmpty, strings.surveyCategories[9]) : strings.interactNothing;
	Scene scene;
	if (!Look(state, scene, false)) {
		ScreenReader::Speak(none, true);
		return;
	}
	std::optional<std::vector<Entity>> items;
	if (!npcs && wanted != Picks::Objects) items = TargetService::Items(state.player, state.session, false);
	struct Pick { Entity entity; int steps = 0; };
	std::vector<Pick> picks;
	for (const auto& entity : items.value_or(std::vector<Entity>{})) {
		if (!CombatTarget::OnScreen(scene.world.player, entity.position)) continue;
		const int steps = Steps(scene.grid, entity.position, Margin(entity));
		if (steps >= 0) picks.push_back({entity, steps});
	}
	for (const auto& entity : scene.entities) {
		const bool usable = npcs ? entity.kind == EntityRadar::Kind::Npc
			: wanted != Picks::Items && (entity.kind == EntityRadar::Kind::Object || entity.kind == EntityRadar::Kind::Corpse);
		if (!usable || entity.unit == Entity::NoUnit || !CombatTarget::OnScreen(scene.world.player, entity.position)) continue;
		const int steps = UseSteps(scene.grid, entity);
		if (steps >= 0) picks.push_back({entity, steps});
	}
	std::stable_sort(picks.begin(), picks.end(), [](const Pick& a, const Pick& b) {
		return a.steps != b.steps ? a.steps < b.steps : a.entity.id < b.entity.id;
	});
	if (picks.empty()) {
		ScreenReader::Speak(none, true);
		return;
	}
	std::vector<const Entity*> things;
	for (const auto& pick : picks) things.push_back(&pick.entity);
	const auto& pick = picks[CurrentTarget::Step(things, TargetService::Held().Get(), delta, true)];
	TargetService::Choose(pick.entity, CurrentTarget::Source::Pick, state.level);
	ScreenReader::Speak(Describe(scene.world, pick.entity, pick.steps), true);
}

namespace {
// D on a target that is used where it stands: walked up to first, however far.
void UseChosen(const Lifecycle& state, const Entity target) {
	if (WarpBusy(state, target, GetTickCount64())) {
		AsyncLog::InfoF(g_context, "[keyboard] use: %s left alone, a way out is still being taken", target.name.c_str());
		return;
	}
	if (!SetOut(state, target, Mode::Interact, "use target", true)) return;
	AsyncLog::InfoF(g_context, "[keyboard] use: the target, id=%u unit=%u name=%s", target.id, target.unit, target.name.c_str());
	// By way of a teleport pad this press only goes there.
	ScreenReader::Speak(g_mode == Mode::Walk ? Format(Strings::Current().walkTo, target.name.c_str()) : target.name, true);
}
}

// D acts on the target and on nothing else. With none it takes the nearest usable thing on screen,
// which becomes the target and is named.
void BeginUse(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	Scene scene;
	if (!Look(state, scene, false, TargetService::Held().Get() != nullptr)) { ScreenReader::Speak(strings.interactNothing, true); return; }
	const auto* target = TargetNow(state, scene);
	switch (CurrentTarget::ForUse(target)) {
	case CurrentTarget::Act::Lost:
	case CurrentTarget::Act::Nowhere: (void)SayAbsent(*target); return;
	case CurrentTarget::Act::Walk: WalkTo(state, target->entity, true); return;
	case CurrentTarget::Act::Use: UseChosen(state, target->entity); return;
	case CurrentTarget::Act::Nearest: break;
	}
	std::vector<Entity> things;
	for (const auto& entity : scene.entities) {
		using EntityRadar::Kind;
		if (entity.unit == Entity::NoUnit) continue;
		if (entity.kind == Kind::Npc || entity.kind == Kind::Object || entity.kind == Kind::Exit || entity.kind == Kind::Corpse)
			things.push_back(entity);
	}
	if (auto items = TargetService::Items(state.player, state.session, false))
		std::move(items->begin(), items->end(), std::back_inserter(things));
	const Entity* nearest = nullptr;
	int fewest = 0;
	for (const auto& thing : things) {
		const int steps = UseSteps(scene.grid, thing);
		if (steps < 0 || steps > UseRange || (nearest && !EntityRadar::UseBefore(thing, steps, *nearest, fewest))) continue;
		if (!CombatTarget::OnScreen(scene.world.player, thing.position)) continue; // only what could be clicked
		nearest = &thing;
		fewest = steps;
	}
	if (!nearest) { ScreenReader::Speak(strings.interactNothing, true); return; }
	if (WarpBusy(state, *nearest, GetTickCount64())) {
		AsyncLog::InfoF(g_context, "[keyboard] use: %s left alone, a way out is still being taken", nearest->name.c_str());
		return;
	}
	TargetService::Choose(*nearest, CurrentTarget::Source::Use, state.level);
	Head(*nearest, Mode::Interact, "use", *nearest);
	AsyncLog::InfoF(g_context, "[keyboard] use: nearest id=%u unit=%u steps=%d name=%s", g_target.id, g_target.unit, fewest, g_target.name.c_str());
	ScreenReader::Speak(g_target.name, true);
}

namespace {
// ---- exploring ----

// No room left that walking alone gets to: the nearest past the teleport pads,
// by the steps of the way, is walked toward as a walk to what the scanner named
// is (SetOut): to the first pad of the way, for D to use. False when the pads
// get to none.
bool ExploreByPad(const Lifecycle& state, const Scene& scene, const RoomGraph::Graph& graph, const std::vector<NativeRooms::Room>& explored) {
	const auto* walking = LevelMemory::Reached(state, scene.world);
	const auto* pads = walking ? LevelMemory::PadReached(state, scene.world) : nullptr;
	if (!pads) return false;
	size_t best = NativeRooms::None;
	int fewest = -1;
	LevelRoute::Pad first;
	for (size_t i = 0; i < graph.rooms.size(); ++i) {
		const auto& room = graph.rooms[i];
		const auto bounds = NativeRooms::Subtiles(room);
		if (std::any_of(explored.begin(), explored.end(), [&](const auto& known) { return known.id == room.id; })
			|| std::find(g_refused.begin(), g_refused.end(), room.id) != g_refused.end()
			|| walking->Within(bounds) != LevelRoute::Reach::Answer::CutOff) continue;
		LevelRoute::Pad pad;
		int steps = 0;
		if (pads->ViaWithin(bounds, pad, &steps) && (fewest < 0 || steps < fewest)) { best = i; fewest = steps; first = pad; }
	}
	if (best == NativeRooms::None) return false;
	const auto thing = LevelMemory::PadThing(state, scene.entities, first);
	if (!thing) return false;
	Head(*thing, Mode::Walk, "explore");
	AsyncLog::InfoF(g_context, "[keyboard] explore: room %zu by teleport pad at %d,%d, %d steps", best, first.x, first.y, fewest);
	ScreenReader::Speak(Strings::Current().exploreTo, true);
	return true;
}

// No room left in reach here: the nearest got to by way of a neighbouring level, by the steps of the
// whole way, is walked toward as far as the crossing out (docs/detours.md). False when there is none.
bool ExploreByDetour(const Lifecycle& state, const Scene& scene, const RoomGraph::Graph& graph,
	const std::vector<NativeRooms::Room>& explored, const std::vector<uint64_t>& cut) {
	std::vector<Entity> rooms;
	for (size_t i = 0; i < graph.rooms.size(); ++i) {
		const auto& room = graph.rooms[i];
		if (std::find(cut.begin(), cut.end(), room.id) == cut.end()
			|| std::find(g_refused.begin(), g_refused.end(), room.id) != g_refused.end()
			|| std::any_of(explored.begin(), explored.end(), [&](const auto& known) { return known.id == room.id; })) continue;
		Entity entity;
		entity.id = static_cast<uint32_t>(i + 1);
		entity.kind = EntityRadar::Kind::Room;
		entity.category = EntityRadar::Category::UnexploredRoom;
		entity.placeId = room.id;
		entity.name = Strings::Current().surveyCategories[12];
		rooms.push_back(std::move(entity));
	}
	const auto detours = DetourService::Find(scene.world, rooms, explored.size() * 2 < graph.rooms.size());
	if (detours.empty() || !SetOut(state, detours.front(), Mode::Walk, "explore")) return false;
	DetourService::Chosen(detours.front());
	AsyncLog::InfoF(g_context, "[keyboard] explore: room %u by way of level %u, out at %.0f,%.0f", detours.front().id,
		detours.front().destinationLevel, detours.front().position.x, detours.front().position.y);
	ScreenReader::Speak(Format(Strings::Current().walkTo, detours.front().name.c_str()), true);
	return true;
}
}

void BeginExplore(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	Scene scene;
	const auto* graph = LevelMemory::Rooms(state);
	if (!graph || !Look(state, scene, false)) { ScreenReader::Speak(strings.terrainUnavailable, true); return; }
	const auto explored = TerrainService::ExploredRooms(state.level, graph->rooms, scene.world.player);
	// A room cut off from here is no place to walk to: 2026-10-02, the Arcane
	// Sanctuary, H ended three times with no way to the room it chose. Looked
	// for at each ask, since a teleport pad changes it.
	std::vector<uint64_t> refused = g_refused;
	if (const auto* reach = LevelMemory::Reached(state, scene.world))
		for (const auto& room : graph->rooms)
			if (reach->Within(NativeRooms::Subtiles(room)) == LevelRoute::Reach::Answer::CutOff) refused.push_back(room.id);
	const size_t cutOff = refused.size() - g_refused.size();
	const auto choice = ExploreGoal::Nearest(*graph, scene.grid, explored, scene.world.player, refused);
	if (!choice.found && cutOff && ExploreByPad(state, scene, *graph, explored)) return;
	if (!choice.found && cutOff && ExploreByDetour(state, scene, *graph, explored, refused)) return;
	if (!choice.found) {
		AsyncLog::InfoF(g_context, "[keyboard] explore: nothing left, %zu rooms, %zu explored, %zu given up, %zu cut off", graph->rooms.size(), explored.size(), g_refused.size(), cutOff);
		ScreenReader::Speak(strings.exploreNothing, true);
		return;
	}
	Entity room;
	room.id = static_cast<uint32_t>(choice.room + 1);
	room.kind = EntityRadar::Kind::Room;
	room.category = EntityRadar::Category::UnexploredRoom;
	room.position = choice.position;
	room.placeId = graph->rooms[choice.room].id;
	room.name = strings.surveyCategories[12];
	Head(room, Mode::Explore, "explore");
	AsyncLog::InfoF(g_context, "[keyboard] explore: room %zu at=%.0f,%.0f hops=%d", choice.room, choice.position.x, choice.position.y, choice.hops);
	ScreenReader::Speak(strings.exploreTo, true);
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
	ScreenReader::Speak(Format(strings.retreatTo, target.name.c_str()), true);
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
	// Another level's cells: what would not come off there, and where the character last stuck.
	g_kept.clear();
	g_moveOrder = g_moveFrom = g_stuckAt = {-1, -1};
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
