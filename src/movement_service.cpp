#include "movement_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "body_state.h"
#include "border_crossing.h"
#include "carried_walk.h"
#include "combat_target.h"
#include "current_target.h"
#include "game_session.h"
#include "hand_notice.h"
#include "known_ground_service.h"
#include "level_areas.h"
#include "level_memory.h"
#include "level_route.h"
#include "look_cost.h"
#include "look_due.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_level_areas.h"
#include "native_object_use.h"
#include "native_rooms.h"
#include "native_world.h"
#include "pack_service.h"
#include "news.h"
#include "pad_watch.h"
#include "pass_through.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "steer_hold.h"
#include "target_service.h"
#include "walk_leg.h"
#include "walk_orders.h"
#include "way_in.h"
#include "way_out.h"
#include "zone_transitions.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::MovementService {
namespace {
using EntityModel::Entity;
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
using CollisionWorld::Position;
using WalkLeg::NoWay;
using WalkLeg::Progress;

// Policy, not game constants. A GUESS each, never measured, unless its line says otherwise. Distances are collision subtiles.
constexpr double CrossBy = 5;         // how far past an area border's crossing a walk goes on: two steps changed the level (MEASURED 2026-09-28, see Beyond)

const D2RL::PluginContext* g_context = nullptr;

Mode g_mode = Mode::Idle;
// What a walk, a use or a retreat heads for: a copy of the current target taken as it sets out, so
// choosing something else on the way does not turn it (TargetService::Held is what is chosen now).
CurrentTarget::Tracked g_order;
Entity& g_target = g_order.entity;
std::optional<Entity> g_goal; // what the order is on the way to: itself, or a thing past a teleport pad
uint64_t g_orderedMs = 0;
int g_purse = -1;           // the player's gold when they set out for a pile
CarriedWalk g_walkOn; // across the border of a level only passed through
std::optional<LevelRoute::Area> g_border; // a walk to an area border with no crossing known yet: the edge to reach
std::atomic<bool> g_retreatWay{true};      // Ctrl+S retreat-direction: a retreat's arrival says which way the way out is
Position g_walkFrom;        // where a walk to the target began
bool g_walkFromSet = false;
WalkLeg::Walk g_walk; // Leg()
std::vector<uint64_t> g_refused; // rooms an exploring walk gave up on, this level
LookDue::Watch g_look; // Due()
uint64_t g_nextOnward = 0; // WalkOn's next look
uint64_t g_unreadSince = 0; // 0 while the world can be read
}

const std::vector<uint64_t>& GivenUp() { return g_refused; }
bool RetreatWay() { return g_retreatWay.load(); }
void SetRetreatWay(bool on) { g_retreatWay = on; }
void Attend(bool casting, uint64_t now) { g_walk.Attend(BodyState::Now().body, casting, now); }

namespace {
void CancelMovement(bool halt) noexcept {
	g_mode = Mode::Idle;
	g_walk.Stop();
	g_walkOn.Clear();
	if (halt) WalkOrders::StandStill();
}
}

void End(const char* reason, bool halt) {
	if (g_mode != Mode::Idle) AsyncLog::InfoF(g_context, "[keyboard] ended: %s", reason);
	CancelMovement(halt);
}

bool Ready(FeatureReport::Group group) {
	if (NativeActions::Available()) return true;
	ScreenReader::Speak(FeatureReport::Off(Strings::Current(), group), true);
	return false;
}

namespace {
constexpr uint64_t SweepMs = 500; // GUESS: how often the floor and the markers left on it are looked at in play
uint64_t g_nextSweep = 0;
}

void Sweep(const Lifecycle& state, uint64_t now) {
	if (now < g_nextSweep) return;
	g_nextSweep = now + SweepMs;
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	WayIn::Note(state, world, now);
	WalkLeg::Watch(world, now);
	LevelMemory::ExpireRefusals(world, now);
	// The floor is remembered here too, twice a second in play: what the arrows
	// walk past is known to a later walk.
	(void)LevelMemory::Remember(state, world);
	if (auto* pads = LevelMemory::PadsOf(state); pads && pads->Stood(world.player))
		AsyncLog::InfoF(g_context, "[keyboard] pads stood at: level %d, by %.0f,%.0f", state.level, world.player.x, world.player.y);
	WalkOrders::TakeOffMarkers(state, world, false);
}

namespace {
// A walk to an area border heads for its crossing, or for the
// shared edge while none is known: the gap in a palisade is seldom at its middle.
std::optional<LevelRoute::Area> BorderOf(const Lifecycle& state, const CollisionWorld::World& world, Entity& target, Mode mode) {
	if (mode != Mode::Walk || !ZoneTransitions::Crosses(target)) return std::nullopt;
	return BorderCrossing::Place(state.player, state.session, state.level, world, target);
}

// ---- walking to the target, and to the nearest thing to use ----

// The character sets out for `heading`, on the way to `goal`.
void Head(const Entity& heading, Mode mode, const char* reason, std::optional<Entity> goal = std::nullopt) {
	ActWatch::Cancel("replaced");
	End(reason, false);
	const auto* target = TargetService::Held().Get();
	CurrentTarget::Tracked order;
	if (target && CurrentTarget::Same(target->entity, heading)) order.beside = target->beside;
	order.entity = heading;
	g_order = std::move(order);
	g_goal = std::move(goal);
	if (g_target.gold) g_purse = NativeGroundItems::PlayerGold();
	g_orderedMs = GetTickCount64();
	g_border.reset();
	g_mode = mode;
	g_walk.Start(mode == Mode::Fight ? WalkOrders::By::Fight : WalkOrders::By::Walk);
	g_look.Ask();
	g_walkFromSet = false;
	g_unreadSince = 0;
}

// Where the way to `target` begins; nothing, and said, when there is none. The whole
// way is looked for before the first step. 2026-10-02, the Arcane Sanctuary: a
// walk to a teleport pad across the void ran for four seconds, to eight cells
// from it, and said "No way" there (07:10:06 to 07:10:10).
//
// Where only teleport pads get to it, the walk goes to the first pad of the way
// and stops there, for the act key to use: "the player should still have to stop and
// interact with it with d. but it's fine if the route has to split into legs
// accounting for each pad" (the user, 2026-10-02). The walk key again goes on
// from where the pad put the player. `usePad`: the act key, which beside that pad uses it.
struct Beginning { Entity leg; Mode mode = Mode::Walk; std::optional<LevelRoute::Area> border; };
std::optional<Beginning> WayTo(const Lifecycle& state, const Entity& target, Mode mode, bool usePad, bool asked) {
	Beginning way{target, mode};
	auto& [leg, by, border] = way;
	Scene scene;
	const bool seen = Look(state, scene, false, false, Play::Errand{&target, &target, mode == Mode::Retreat, true});
	if (seen) border = BorderOf(state, scene.world, leg, mode);
	if (seen && NoWay(state, scene, leg, UseReach + HalfFootprint(leg), border)) {
		const auto first = WalkLeg::FirstPad(state, scene, leg);
		if (!first) {
			ActWatch::Cancel("replaced"); // the stop cuts short what was ordered before, a border crossing say
			End("no way", true);
			AsyncLog::InfoF(g_context, "[keyboard] walk: not begun, no way on foot from %.0f,%.0f to %s at %.0f,%.0f%s",
				scene.world.player.x, scene.world.player.y, target.name.c_str(), leg.position.x, leg.position.y,
				border ? ", no crossing known on its edge" : "");
			KnownGroundService::SayNoWay(state, scene.world, leg, border, asked);
			return std::nullopt;
		}
		leg = *first;
		border.reset();
		if (mode == Mode::Explore) by = Mode::Walk; // to the pad, not into a room
		if (usePad) by = Play::AtThing(leg, scene.world.player) ? Mode::Interact : Mode::Walk;
		AsyncLog::InfoF(g_context, "[keyboard] walk: by teleport pad at %.0f,%.0f, the first of the way to %s at %.0f,%.0f",
			leg.position.x, leg.position.y, target.name.c_str(), target.position.x, target.position.y);
	}
	return way;
}
// A walk to `target`, a retreat's too: false when it is not begun. `asked`: by a key, whose answer that is.
bool SetOut(const Lifecycle& state, const Entity& target, Mode mode, const char* reason, bool usePad = false, bool asked = true) {
	const auto way = WayTo(state, target, mode, usePad, asked);
	if (!way) return false;
	Head(way->leg, way->mode, reason, target);
	g_border = way->border;
	return true;
}

}

// Unexplored ground is reached by standing in the room, anything else by coming up to it.
void WalkTo(const Lifecycle& state, const Entity target, bool usePad) {
	const bool explore = target.kind == EntityModel::Kind::Room && target.category == EntityModel::Category::UnexploredRoom;
	if (!SetOut(state, target, explore ? Mode::Explore : Mode::Walk, "walk to target", usePad)) return;
	AsyncLog::InfoF(g_context, "[keyboard] walk to id=%u at=%.0f,%.0f name=%s", target.id, target.position.x, target.position.y, target.name.c_str());
	TargetService::SayStart(target);
}

void BeginWalk(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.worldUnread, true); return; }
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
// pass-through's border as PassThrough::Relay says; whatever else was under way is over.
void CarryWalk(const Lifecycle& state, uint64_t now) {
	const bool walking = g_mode == Mode::Walk && g_target.kind == EntityModel::Kind::Exit;
	const uint32_t destination = walking ? g_target.destinationLevel : g_walkOn.Crossed(state.session, state.cameFrom);
	End("lifecycle", false);
	if (!destination || !state.cameFrom || !state.level) return;
	const auto from = static_cast<uint32_t>(state.cameFrom), to = static_cast<uint32_t>(state.level);
	bool across = false;
	if (std::vector<NativeLevelAreas::Area> areas; NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas))
		for (const auto& crossing : LevelAreas::Neighbours(areas, to)) across = across || crossing.level == from;
	if (const uint32_t onward = PassThrough::Relay(from, to, destination, across)) g_walkOn.Arrive(state.session, state.level, onward, now);
}

// The carried walk sets out again once the exit it goes on to is read on this level.
void WalkOn(const Lifecycle& state, uint64_t now) {
	const uint32_t destination = g_walkOn.Destination();
	const auto next = g_walkOn.Tick(state.session, state.level, g_mode == Mode::Idle, ActWatch::Owes(), now);
	if (next == CarriedWalk::Next::Drop || next == CarriedWalk::Next::GiveUp) {
		AsyncLog::InfoF(g_context, "[keyboard] walk on: given up on level %d", state.level);
		if (next == CarriedWalk::Next::GiveUp)
			News::Note(News::Kind::Outcome, Format(Strings::Current().walkNoRoute, NativeEntities::LevelName(destination).c_str()));
		g_walkOn.Clear();
	}
	if (next != CarriedWalk::Next::Look || now < g_nextOnward) return;
	g_nextOnward = now + LookDue::RestMs; // the exits of a level just come into: nothing cheap tells that they are there
	Scene scene;
	if (!Look(state, scene, true, true)) return;
	const auto way = std::find_if(scene.entities.begin(), scene.entities.end(), [&](const Entity& entity) {
		return entity.kind == EntityModel::Kind::Exit && entity.category == EntityModel::Category::Exit
			&& entity.unit == Entity::NoUnit && entity.destinationLevel == destination; });
	if (way == scene.entities.end()) return;
	const Entity target = *way;
	g_walkOn.Clear();
	if (!TargetService::Held().Get()) TargetService::Choose(target, CurrentTarget::Source::Route);
	if (!SetOut(state, target, Mode::Walk, "walk on", false, false)) return;
	AsyncLog::InfoF(g_context, "[keyboard] walk on to id=%u at=%.0f,%.0f name=%s", target.id, target.position.x, target.position.y,
		target.name.c_str());
	News::Note({.kind = News::Kind::WayOn, .words = [target] { // while it goes there
		return g_mode == Mode::Walk && CurrentTarget::Same(g_target, target) ? Play::NameOf(target) : std::string{}; }});
}

namespace {
// What became of the walk to the target.
void Note(const char* text) { News::Note(News::Kind::Outcome, text, g_target.id); }
// "Arrived, Rogue Encampment, down left, 3": where the way out lies from where the player stands by then.
void NoteRetreated(const Entity& way) {
	News::Note({.kind = News::Kind::Outcome, .words = [way] {
		Scene scene;
		const bool read = Look(GameSession::Now(), scene, false);
		return Format(Strings::Current().walkArrived, (read ? Describe(scene.world, way, -1) : Play::NameOf(way)).c_str());
	}, .about = way.id});
}

// Whether the walk's end is to use an object that the game would not take from where the character stands. Then it goes on to
// another cell.
bool NotTakenHere(Position player) {
	const bool uses = g_mode == Mode::Interact ? CurrentTarget::Usable(g_target) : g_mode == Mode::Walk && g_target.kind == EntityModel::Kind::Exit;
	if (!uses || g_target.unit != static_cast<uint8_t>(Unit::Object)) return false;
	const auto answer = NativeObjectUse::Ask(g_target.id);
	if (answer != NativeObjectUse::Answer::TooFar && answer != NativeObjectUse::Answer::Barred) return false;
	NativeObjectUse::Note("not sent", g_target.id);
	g_walk.Spend(player);
	g_look.Ask();
	return true;
}

// The game's use of what was walked to; what comes of it is ActWatch's to tell. A second way out while
// the first is being taken is not sent, but kept.
void UseTarget(const Lifecycle& state, uint64_t now) {
	if (!CurrentTarget::Usable(g_target)) return;
	if (WayOut::Busy(state, g_target, now)) return WayOut::Keep(state, g_target, now);
	const bool holding = HandNotice::Holding(g_context);
	if (!NativeActions::Interact(static_cast<Unit>(g_target.unit), g_target.id)) return TargetService::NoteOutcome(g_target, Strings::Current().outcomeRefused);
	WalkOrders::Overtaken();
	// The game takes no click with an item in hand: that is what came of it, not "Refused".
	if (holding) HandNotice::Say(g_context, "on use");
	else {
		if (CurrentTarget::Warps(g_target)) WayOut::Used(now);
		ActWatch::Start(state, g_target, now, false, g_target.gold ? g_purse : -1);
	}
}

// What a walk come to its end leaves for the act key: a place reached is done with, and a teleport pad or
// the way out a retreat went to is there to be taken, in place of what was chosen before it.
void Settle(bool retreat) {
	const bool takes = g_target.padClass || (retreat && (CurrentTarget::Usable(g_target) || ZoneTransitions::Crosses(g_target)));
	if (takes && CurrentTarget::ArrivalTakesOver(TargetService::Held().Get(), g_goal, g_orderedMs))
		TargetService::Choose(g_target, CurrentTarget::Source::Use);
	else if (!retreat && CurrentTarget::DoneOnArrival(g_target)) TargetService::Finish(g_target, "reached");
}
// The world cannot be read: for a moment a walk goes on as it was ordered, then it is over.
void Unread(uint64_t now) {
	if (!g_unreadSince) g_unreadSince = now;
	if (now - g_unreadSince < SteerHold::UnreadMs) return;
	End("the world cannot be read", true);
	Note(Strings::Current().worldUnread);
}
}

std::optional<Entity> Walk(const Lifecycle& state, uint64_t now) {
	const LookCost::Timer timer(LookCost::Part::Whole);
	const auto& strings = Strings::Current();
	Scene scene;
	// All but exploring look as far as the scanner does.
	if (!Look(state, scene, g_target.kind == EntityModel::Kind::Exit, g_mode != Mode::Explore,
		Play::Errand{&g_target, g_goal ? &*g_goal : nullptr, g_mode == Mode::Retreat})) { Unread(now); return std::nullopt; }
	const std::string name = Play::NameOf(g_target);
	CurrentTarget::Observe(g_order, ReadingOf(state, scene, &g_target, true));
	// A walk to a pack's member dead or gone goes on to the pack's next aim; with the pack over, its end is the outcome.
	if (g_order.loss != CurrentTarget::Loss::None && g_mode != Mode::Retreat && PackService::Holds(g_target.id)) {
		const auto ends = PackService::Ends();
		(void)PackService::Follow(scene, Play::Monsters(scene), false, {true, CombatTarget::RangedReach, std::nullopt}, true);
		if (PackService::Active()) {
			const Entity next = TargetService::Held().Get()->entity;
			g_order = {};
			g_order.entity = next;
			return std::nullopt;
		}
		if (PackService::Ends() != ends) { End("the pack is over", true); return std::nullopt; }
	}
	if (g_order.loss != CurrentTarget::Loss::None || !g_order.placed) {
		// The game picks gold up by itself as the character nears it: whose it was is for the watch to say.
		if (g_order.loss != CurrentTarget::Loss::None && g_target.gold && g_mode != Mode::Retreat) {
			End("the gold is off the ground", true);
			ActWatch::Start(state, g_target, now, false, g_purse);
			return std::nullopt;
		}
		if (g_mode != Mode::Retreat) {
			End("target gone", true);
			if (g_order.loss != CurrentTarget::Loss::None) TargetService::Finish(g_target, "lost on the way, and said so");
			Play::SayLost(g_order, false);
			return std::nullopt;
		}
		// A portal closes: where it stood is still the way in.
		AsyncLog::InfoF(g_context, "[keyboard] retreat: %s is gone, on to where it was, %.0f,%.0f", name.c_str(), g_target.position.x, g_target.position.y);
		g_target.unit = Entity::NoUnit;
		g_order.loss = CurrentTarget::Loss::None;
	}
	if (g_mode == Mode::Fight && CombatTarget::OnScreen(scene.world.player, g_target.position)
		&& Steps(scene.grid, g_target.position, Margin(g_target)) >= 0) return g_target;
	g_border = BorderOf(state, scene.world, g_target, g_mode);
	if (!g_walkFromSet) { g_walkFrom = scene.world.player; g_walkFromSet = true; }
	const double reach = UseReach + HalfFootprint(g_target);
	if (g_mode == Mode::Explore && InTargetRoom(state, scene.world.player)) {
		End("explored", true);
		TargetService::Finish(g_target, "reached");
		TargetService::NoteOutcome(g_target, strings.walkArrived);
		return std::nullopt;
	}
	const auto noWay = [&] { End("no way", true); KnownGroundService::SayNoWay(state, scene.world, g_target, g_border, false); };
	// Cut off, as the map now shows: said here, not from the edge nearest the thing.
	if (g_mode != Mode::Interact && NoWay(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, g_border)) {
		// Whether a room H offered has any floor at all, or lies wholly behind the level's edge (docs/live-bugs.md).
		LevelRoute::Ledger ground;
		if (const auto* map = LevelMemory::Remember(state, scene.world))
			if (const auto goal = LevelMemory::GoalOf(state, g_target, g_border)) ground = LevelRoute::Count(*map, *goal);
		AsyncLog::InfoF(g_context, "[keyboard] walk: no way on foot from %.0f,%.0f to %s at %.0f,%.0f: of its %d cells %d seen, %d open",
			scene.world.player.x, scene.world.player.y, name.c_str(), g_target.position.x, g_target.position.y, ground.cells, ground.seen, ground.open);
		noWay();
		return std::nullopt;
	}
	// On the long way to an enemy whoever stands there is still found out by the stall, which says so: fight_walk_tests holds it to that.
	const auto round = g_mode == Mode::Retreat ? WalkLeg::Round::Everyone : g_mode == Mode::Fight ? WalkLeg::Round::Nobody : WalkLeg::Round::Standing;
	const Progress progress = g_walk.Advance(state, scene, g_target, g_mode == Mode::Explore ? 0 : reach, g_border, round, now);
	if (progress != Progress::Unreadable) g_unreadSince = 0;
	switch (progress) {
	case Progress::Arrived:
		if (NotTakenHere(scene.world.player)) break;
		if (g_mode == Mode::Interact && CurrentTarget::Usable(g_target)) {
			AsyncLog::InfoF(g_context, "[keyboard] use id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
			End("used", false);
			if (g_target.padClass) PadWatch::Start(state, g_target, scene.world.player, now);
			UseTarget(state, now);
		} else if (g_mode == Mode::Walk && g_target.kind == EntityModel::Kind::Exit) {
			// An exit is taken, not stood beside: stairs or a doorway are used as
			// the act key uses them; an area border is walked on across. The area's name
			// is the arrival, so none is said here.
			End("arrived", false);
			// Into a level only passed through the walk goes on, to its gate: nothing is arrived at yet.
			const uint32_t onward = PassThrough::Onward(g_target.destinationLevel);
			if (g_target.unit == Entity::NoUnit && onward && onward != static_cast<uint32_t>(state.level))
				g_walkOn.Cross(state.session, state.level, g_target.destinationLevel);
			if (g_target.unit != Entity::NoUnit) {
				AsyncLog::InfoF(g_context, "[keyboard] take exit id=%u unit=%u name=%s", g_target.id, g_target.unit, name.c_str());
				UseTarget(state, now);
			} else {
				const Position beyond = Beyond(scene.world.player, g_target.position);
				AsyncLog::InfoF(g_context, "[keyboard] cross into %s: on to %.0f,%.0f", name.c_str(), beyond.x, beyond.y);
				if (WalkOrders::Order(WalkOrders::By::Walk, state, scene.world, beyond, now)) ActWatch::Start(state, g_target, now);
				else TargetService::NoteOutcome(g_target, strings.outcomeRefused);
			}
		} else if (g_mode == Mode::Retreat && RetreatWay()) {
			// Which way to go on, to take the way out at once when chased (a tester, 2026-11-21).
			// An area border's crossing is its last cell on this side: said is the way past it.
			End("arrived", true);
			Entity way = g_target;
			if (way.unit == Entity::NoUnit && ZoneTransitions::Crosses(way)) way.position = Beyond(scene.world.player, way.position);
			AsyncLog::InfoF(g_context, "[keyboard] retreat arrived at %.0f,%.0f: %s", scene.world.player.x, scene.world.player.y, name.c_str());
			NoteRetreated(way);
			Settle(true);
		} else {
			const bool retreat = g_mode == Mode::Retreat;
			End("arrived", true);
			TargetService::NoteOutcome(g_target, strings.walkArrived);
			Settle(retreat);
		}
		break;
	case Progress::Blocked:
		if (g_walk.Reroute(scene, now)) { Note(strings.walkGoingRound); break; }
		if (g_mode == Mode::Explore) {
			// This room cannot be got into from here; the next ask tries another.
			g_refused.push_back(g_target.placeId);
			AsyncLog::InfoF(g_context, "[keyboard] explore: gave up on room %llu", static_cast<unsigned long long>(g_target.placeId));
		}
		End("blocked", true);
		TargetService::NoteOutcome(g_target, strings.walkBlocked);
		break;
	case Progress::NoRoute:    noWay(); break;
	case Progress::OutOfReach:
		End("the game takes its use from nowhere that can be walked to", true);
		TargetService::NoteOutcome(g_target, strings.targetOutOfReach);
		break;
	case Progress::NotTaken:
		End("the game takes no orders", false);
		TargetService::NoteOutcome(g_target, strings.outcomeRefused);
		break;
	case Progress::Unreadable: Unread(now); break;
	case Progress::Going:      break;
	}
	return std::nullopt;
}

// ---- the act key ----

void Use(const Lifecycle& state, const Entity target, bool reachable) {
	if (const uint64_t now = GetTickCount64(); WayOut::Busy(state, target, now)) {
		if (g_mode != Mode::Idle && g_mode != Mode::Steer) {
			ActWatch::Cancel("replaced");
			End("a way out is to be taken", true);
		}
		return WayOut::Keep(state, target, now);
	}
	if (reachable) Head(target, Mode::Interact, "use", target);
	else if (!SetOut(state, target, Mode::Interact, "use target", true)) return;
	AsyncLog::InfoF(g_context, "[keyboard] use: %s id=%u unit=%u name=%s", reachable ? "the nearest," : "the target,", target.id, target.unit, target.name.c_str());
	// By way of a teleport pad this press only goes there.
	TargetService::SayStart(target);
}

bool SetOutToStrike(const Lifecycle& state, const Entity enemy) {
	if (!SetOut(state, enemy, Mode::Fight, "enemy to strike", true)) return false;
	AsyncLog::InfoF(g_context, "[keyboard] strike: walking to id=%u at=%.0f,%.0f name=%s", enemy.id, enemy.position.x, enemy.position.y, enemy.name.c_str());
	TargetService::SayStart(enemy);
	return g_mode == Mode::Fight;
}

// ---- retreating ----

// Ctrl+R: back to the way the player came into the level, walked as a walk to
// what the scanner named is walked, and no further: room to drink and heal,
// not a way out of the fight worked out from the monsters. 2026-10-02, the
// Arcane Sanctuary, come into by its waypoint: Ctrl+R said "No way out found"
// and Shift+R "The way back is not known" with the waypoint on the scanner's
// list, and Alt+R said "Retreating to passage" where the player stood. The
// user: "collapse retreat to control+r autowalks immediately to the way the
// player entered from. everything else is dangerous and failure prone."
void BeginRetreat(const Lifecycle& state) {
	const auto& strings = Strings::Current();
	if (!Ready()) return;
	const auto back = WayIn::Find(state);
	if (!back) {
		// Not looked at yet in this level: the world could not be read.
		ScreenReader::Speak(strings.worldUnread, true);
		return;
	}
	const Entity& target = back->target;
	if (!SetOut(state, target, Mode::Retreat, "retreat")) return;
	AsyncLog::InfoF(g_context, "[keyboard] retreat to %s at %.0f,%.0f, %s", target.name.c_str(), target.position.x, target.position.y, back->how);
	ScreenReader::Speak(Format(strings.retreatTo, Play::NameOf(target).c_str()), true);
}

Mode CurrentMode() { return g_mode; }
bool Underway() { return g_mode != Mode::Idle || g_walkOn.Active(); }
bool HeadsForGold() { return g_mode != Mode::Idle && g_target.gold.has_value(); }

namespace {
void Lend(Mode mode) {
	g_mode = mode;
	g_look.Ask();
}
}
void StartFight() { Lend(Mode::Fight); }
void StartSteer() { Lend(Mode::Steer); }
WalkLeg::Walk& Leg() { return g_walk; }

namespace {
LookDue::Facts FactsNow(uint64_t now, bool waits) {
	const LookCost::Timer timer(LookCost::Part::Watch);
	const auto& body = BodyState::Now();
	LookDue::Facts facts{.now = now, .waits = waits, .orderFrom = g_walk.OrderFrom()};
	if (body.read) facts.player = body.at;
	if (g_walk.Busy()) facts.able = LookDue::Able::Busy;
	else if (body.body == BodyState::Body::Standing) facts.able = LookDue::Able::Standing;
	else if (body.body == BodyState::Body::Moving) facts.able = LookDue::Able::Moving;
	const auto thing = g_walk.Toward().value_or(WalkLeg::Walk::Goal{});
	const auto round = NativeEntities::GlanceRound(GameSession::Now().player, thing.unit, thing.id);
	facts.living = round.living;
	facts.thing = thing.id;
	facts.thingAt = round.thing;
	return facts;
}
}

bool Due(uint64_t now, bool early) {
	if (g_walk.TakeRerouted()) g_look.Ask(); // nothing else changes as the character stands blocked
	if (g_mode == Mode::Idle || !g_look.Due(FactsNow(now, early))) return false;
	const auto& body = BodyState::Now();
	// The death screen speaks for a player who died on the way.
	if (body.body != BodyState::Body::Down) return true;
	ActWatch::Cancel("player took over");
	End("the player died", false);
	return false;
}

void EnterLevel() {
	g_refused.clear();
	WalkOrders::EnterLevel();
	// Where a new level is first stood in is the way in: looked at the first moment in play.
	g_nextSweep = 0;
	PadWatch::Cancel();
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	WayIn::Register(context);
	PadWatch::Register(context);
}

void CancelAfterFault(bool halt) noexcept {
	CancelMovement(halt);
	PadWatch::Cancel();
}

void Reset() {
	g_refused.clear();
	WayIn::Reset();
	g_context = nullptr;
}
}
