#include "steer_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "auto_walk.h"
#include "back_away.h"
#include "beacon_service.h"
#include "current_target.h"
#include "level_memory.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_world.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "steer_keys.h"
#include "target_service.h"
#include "tutorial.h"
#include "walk_leg.h"
#include "walk_orders.h"
#include "wall_slide_service.h"
#include "zone_transitions.h"

#include <windows.h>
#include <atomic>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::SteerService {
namespace {
using EntityRadar::Entity;
using MovementService::Mode;
using Play::Command;
using Play::Distance;
using Play::Format;
using Play::Scene;
using Radar::Position;
using SteerKeys::Key;
using WalkLeg::Progress;

// Policy, not game constants.
constexpr uint64_t StepMs = 200;     // how often a held arrow gives its next order
constexpr double Stride = 10;        // how far ahead a held arrow aims, in subtiles
constexpr uint64_t TryMs = 2000;    // how long the console holds a key
constexpr uint64_t UnreadMs = 2000; // the world unread for this long is told, as a walk tells it
constexpr int MaxRefusals = 3;      // ways the game refuses one after another before S counts as cornered
constexpr uint64_t RefusedMs = 2000; // and then it waits this long before it tries again

const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_try{Command::None};
Key g_tried = Key::None;
uint64_t g_tryUntil = 0;

SteerKeys::Held g_keys;
DirectionFrame::Arrows g_arrows;
SteerKeys::Held::Keys g_pressed; // since the last update
Key g_doing = Key::None;
uint64_t g_nextStep = 0, g_nextBeside = 0; // an arrow's next order, and its next look for markers beside the character
Position g_pushing{};      // the way a held arrow found no step at its last look; zero when it found one
uint64_t g_session = 0;
int g_level = 0;
bool g_moving = false;     // the character may be walking on an order
Key g_late = Key::None;    // pressed while a cast was under way, and its turn still to come
bool g_over = false;       // the hold has said how it ended; nothing more until something changes
uint64_t g_unreadSince = 0;

// ---- toward ----
std::optional<Entity> g_toward; // the target as W set out for it
std::optional<Entity> g_pad;    // the teleport pad that is the first leg of the way there
SteerKeys::Arrival g_arrival;
WalkLeg::Walk g_walk;

// ---- away ----
BackAway::Watch g_watch;
BackAway::Course g_course;
AutoWalk::Walker g_walker;
bool g_fled = false;       // this hold had enemies to get away from
bool g_answered = false;   // a direction was said in answer to the key
bool g_saidRefused = false;
int g_refusals = 0;
Position g_refusedAt{};
uint64_t g_waitUntil = 0;

const char* Name(Key key) { return key == Key::Toward ? "toward" : "away"; }

// The character stands still; the key may be held on.
void Stand() {
	g_walk.Stop();
	g_walker.Stop();
	if (std::exchange(g_moving, false)) (void)NativeActions::Halt();
}
// How the hold ended, said once.
void Over(const std::string& text) {
	Stand();
	g_over = true;
	ScreenReader::Speak(text, true);
}

void Begin(Key key) {
	g_over = false;
	g_unreadSince = 0;
	g_arrival = {};
	g_toward.reset();
	g_pad.reset();
	g_watch.Clear();
	g_course.Start();
	g_fled = g_answered = g_saidRefused = false;
	g_refusals = 0;
	g_waitUntil = 0;
	AsyncLog::InfoF(g_context, "[steer] %s", Name(key));
	Tutorial::Carried(key == Key::Toward ? Command::Toward : Command::Away);
}

void Unread(uint64_t now) {
	if (!g_unreadSince) g_unreadSince = now;
	if (!g_over && now - g_unreadSince >= UnreadMs) Over(Strings::Current().terrainUnavailable);
}

// ---- toward the target ----

void Toward(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	const auto* held = TargetService::Held().Get();
	if (!held) {
		if (!g_over) Over(strings.targetMissing);
		return;
	}
	// What the player points at while the key is held is walked to from then on.
	const bool another = !g_toward || !CurrentTarget::Same(held->entity, *g_toward);
	if (another) {
		g_toward = held->entity;
		g_pad.reset();
		g_arrival = {};
		g_over = false;
		g_walk.Stop();
	}
	if (g_over) return;
	Scene scene;
	if (!Play::Look(state, scene, held->entity.kind == EntityRadar::Kind::Exit, true, true)) { Unread(now); return; }
	const auto* target = Play::TargetNow(state, scene);
	if (!target) return;
	if (Play::SayAbsent(*target)) { Stand(); g_over = true; return; }
	g_toward = target->entity;
	if (another) {
		TargetService::SayStart(target->entity);
		AsyncLog::InfoF(g_context, "[steer] toward id=%u at=%.0f,%.0f name=%s", target->entity.id, target->entity.position.x,
			target->entity.position.y, target->entity.name.c_str());
	}

	const auto& player = scene.world.player;
	Entity goal = g_pad ? *g_pad : target->entity;
	std::optional<LevelRoute::Area> border;
	if (!g_pad && ZoneTransitions::Crosses(goal)) border = BeaconService::PlaceBorder(state.player, state.session, state.level, scene.world, goal);
	// Unexplored ground is reached by standing in the room, anything else by coming up to it.
	const bool room = goal.category == EntityRadar::Category::UnexploredRoom;
	const auto reachOf = [](const Entity& entity) { return Play::UseReach + Play::HalfFootprint(entity); };
	double reach = room ? 0 : reachOf(goal);
	if (WalkLeg::NoWay(state, scene, goal, reach, border)) {
		LevelRoute::Pad pad;
		std::optional<Entity> first;
		if (!g_pad && LevelMemory::PadWay(state, scene.world, goal, pad)) first = LevelMemory::PadThing(state, scene.entities, pad);
		if (!first) { Over(Format(strings.walkNoRoute, Play::NameOf(goal).c_str())); return; }
		g_pad = goal = *first;
		border.reset();
		reach = reachOf(goal);
	}
	const bool inside = room && !g_pad && std::abs(player.x - goal.position.x) < goal.halfSize.x && std::abs(player.y - goal.position.y) < goal.halfSize.y;
	switch (g_arrival.Look(inside ? 0 : Distance(player, goal.position), reach)) {
	case SteerKeys::Arrival::Step::Stay: Stand(); return;
	case SteerKeys::Arrival::Step::Arrived:
		Stand();
		AsyncLog::InfoF(g_context, "[steer] arrived at %.0f,%.0f", player.x, player.y);
		ScreenReader::Speak(Format(strings.beaconArrived, Play::NameOf(goal).c_str()), true);
		// A place is done with once reached; a border is, only once crossed.
		if (!g_pad && !ZoneTransitions::Crosses(goal) && CurrentTarget::DoneOnArrival(goal)) {
			TargetService::Finish(goal, "reached");
			g_over = true;
		}
		return;
	case SteerKeys::Arrival::Step::Walk: break;
	}
	// One that walks off itself keeps its distance: that is no stall of the walk.
	if (!g_walk.Active()) g_walk.Start(goal.kind == EntityRadar::Kind::Enemy || goal.kind == EntityRadar::Kind::Player);
	g_moving = true;
	const auto progress = g_walk.Advance(state, scene, goal, reach, border, Radar::Layer::Terrain, now);
	if (progress != Progress::Unreadable) g_unreadSince = 0;
	switch (progress) {
	case Progress::Blocked:
		if (!g_walk.Reroute(scene, now)) Over(Format(strings.walkBlocked, Play::NameOf(goal).c_str()));
		break;
	case Progress::NoRoute:    Over(Format(strings.walkNoRoute, Play::NameOf(goal).c_str())); break;
	case Progress::NotTaken:   Over(strings.actionsUnavailable); break;
	case Progress::Unreadable: Unread(now); break;
	case Progress::Arrived:
	case Progress::Going:      break;
	}
}

// ---- away from the enemies ----

// The enemies to get away from, into `watch`.
void Threats(const Scene& scene, BackAway::Watch& watch, uint64_t now) {
	const auto* held = TargetService::Held().Get();
	std::vector<BackAway::Foe> seen;
	for (const auto& monster : Play::Monsters(scene)) {
		// What cannot come after the player nor shoot, a barricade say, is not fled.
		if ((monster.steps < 0 && !monster.sight) || (monster.entity.immobile && !monster.entity.enemy.ranged)) continue;
		seen.push_back({monster.entity.id, monster.entity.position, held && CurrentTarget::Same(held->entity, monster.entity)});
	}
	std::vector<uint32_t> alive;
	for (const auto& entity : scene.entities) if (entity.kind == EntityRadar::Kind::Enemy) alive.push_back(entity.id);
	watch.Look(scene.world.player, seen, alive, now);
}

BackAway::Ground GroundOf(const Lifecycle& state, const Scene& scene) {
	const auto* graph = LevelMemory::Rooms(state);
	return {scene.world, scene.grid, graph ? &graph->rooms : nullptr};
}

// S has nowhere to go: said once until the player has got away from there.
void Cornered(const Scene& scene) {
	Stand();
	AsyncLog::InfoF(g_context, "[steer] away: nowhere to go from %.0f,%.0f, %zu enemies", scene.world.player.x, scene.world.player.y, g_watch.Foes().size());
	ScreenReader::Speak(Strings::Current().awayBlocked, true);
}

void Away(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	Scene scene;
	if (!Play::Look(state, scene, false, false, true)) { Unread(now); return; }
	g_unreadSince = 0;
	Threats(scene, g_watch, now);
	auto foes = g_watch.Foes();
	if (!foes.empty()) {
		g_fled = true;
		if (std::exchange(g_over, false)) g_course.Start(); // they are back: the way is said again
	} else {
		if (g_over) return;
		// None on screen: it backs away from the target, whatever that is. One that began by getting away
		// from enemies ends when they are gone, unless the target is the enemy that was left behind.
		const auto* target = TargetService::Held().Get();
		if (!target || (g_fled && target->entity.kind != EntityRadar::Kind::Enemy)) { Over(strings.targetNone); return; }
		if (!Play::Look(state, scene, target->entity.kind == EntityRadar::Kind::Exit, true, true)) return;
		target = Play::TargetNow(state, scene);
		if (!target) return;
		if (Play::SayAbsent(*target)) { Stand(); g_over = true; return; }
		foes = {{target->entity.id, target->entity.position, true}};
	}
	if (now < g_waitUntil) return;
	const auto step = g_course.Look(GroundOf(state, scene), foes, g_watch.Beyond(), now);
	if (step.say == BackAway::Course::Say::Cornered) Cornered(scene);
	if (step.say == BackAway::Course::Say::Direction) {
		AsyncLog::InfoF(g_context, "[steer] away from %zu enemies at %.0f,%.0f: to %.0f,%.0f, %.1f farther", foes.size(), scene.world.player.x,
			scene.world.player.y, step.way->goal.x, step.way->goal.y, step.way->gain);
		// The first answers the key; a turn on the way lets what is being said finish.
		ScreenReader::Speak(SpokenDirection::Of(step.way->heading, strings), !std::exchange(g_answered, true));
	}
	if (!step.way) { Stand(); return; }
	if (!g_walker.Active()) g_walker.Start();
	AutoWalk::Settings walking;
	walking.layer = Radar::Layer::Movement;
	walking.headwayMs = 0; // there is no end to come nearer to
	const auto walked = g_walker.Tick(scene.world, step.way->leg, now, walking);
	if (Distance(scene.world.player, g_refusedAt) >= BackAway::Course::CorneredAgain) { g_refusals = 0; g_saidRefused = false; }
	if (walked.event == AutoWalk::Event::Blocked) {
		// The game would not walk there: another way is looked for round it.
		const size_t shut = LevelMemory::NoteRefusal(scene.world, g_walker.LastOrder(), now);
		AsyncLog::InfoF(g_context, "[steer] away: refused toward %.0f,%.0f from %.0f,%.0f, %zu cells newly shut", g_walker.LastOrder().x, g_walker.LastOrder().y,
			scene.world.player.x, scene.world.player.y, shut);
		g_refusedAt = scene.world.player;
		g_walker.Start();
		if (!shut || ++g_refusals >= MaxRefusals) {
			g_refusals = 0;
			g_waitUntil = now + RefusedMs;
			if (!std::exchange(g_saidRefused, true)) Cornered(scene);
			else Stand();
		}
	} else if (walked.event == AutoWalk::Event::Order) {
		g_moving = true;
		if (!WalkOrders::Order(state, scene.world, walked.order, now)) { Over(strings.actionsUnavailable); Drop(); }
	}
}

// ---- the arrows ----

// The push into a wall, refused by the mod since the game is given no order to refuse:
// the wall bump and the radar's wall ahead hear it as they hear the stick's.
void Push(Position heading) { WallSlideService::CountRefusal(static_cast<float>(heading.x), static_cast<float>(heading.y)); }

}

bool Step(const Lifecycle& state, uint64_t now) {
	const Position heading = DirectionFrame::Heading(g_arrows);
	if (now < g_nextStep) {
		// Between looks the push goes on every tick, as a held stick retries every frame:
		// one look every StepMs, slowed by a long tick, would outlast the bump's releaseMs
		// and thud again.
		if (heading.x == g_pushing.x && heading.y == g_pushing.y) Push(heading);
		return false;
	}
	g_nextStep = now + StepMs;
	g_pushing = {};
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return false;
	// As far that way as the body walks straight, so a wall stops the walk at the wall.
	for (double reach = Stride; reach >= 1; reach -= 1) {
		const Position aim{std::round(world.player.x + heading.x * reach), std::round(world.player.y + heading.y * reach)};
		if (Distance(aim, world.player) < 1 || !AutoWalk::Straight(world, world.player, aim)) continue;
		(void)WalkOrders::Order(state, world, aim, now);
		return true;
	}
	// No step that way at all: a marker left beside the character is one of
	// the things that does it, and no order is given here for the game to refuse.
	// The bump's own contact test keeps a creature in the way silent: only terrain thuds.
	g_pushing = heading;
	Push(heading);
	if (now >= g_nextBeside) {
		g_nextBeside = now + WalkOrders::StuckMs;
		WalkOrders::TakeOffMarkers(state, world, true);
	}
	return false;
}

bool ArrowsTurn(DirectionFrame::Arrows arrows, Play::Requests& requests, bool inPlay, uint64_t now) {
	SteerKeys::Held::Keys down{.toward = requests.Held(Command::Toward), .away = requests.Held(Command::Away)};
	g_pressed = {.toward = requests.TakeBegun(Command::Toward), .away = requests.TakeBegun(Command::Away)};
	if (!inPlay) {
		g_arrows = {};
		g_keys.Drop();
		g_doing = Key::None;
		g_late = Key::None;
		g_moving = false;
		return false;
	}
	if (const Command hold = g_try.exchange(Command::None); hold != Command::None) {
		g_tried = hold == Command::Toward ? Key::Toward : Key::Away;
		g_tryUntil = now + TryMs;
		(g_tried == Key::Toward ? g_pressed.toward : g_pressed.away) = true;
	}
	if (now < g_tryUntil) (g_tried == Key::Toward ? down.toward : down.away) = true;
	const auto heading = DirectionFrame::Heading(arrows);
	down.arrows = heading.x != 0 || heading.y != 0; // two that cancel out ask for nothing
	g_pressed.arrows = down.arrows && ((arrows.up && !g_arrows.up) || (arrows.right && !g_arrows.right)
		|| (arrows.down && !g_arrows.down) || (arrows.left && !g_arrows.left));
	g_arrows = arrows;
	g_keys.Update(down, g_pressed);
	return g_keys.Current() == Key::Arrows;
}

void Take(const Lifecycle& state, bool wait) {
	const Key key = g_keys.Current();
	const Mode mode = MovementService::CurrentMode();
	const bool ours = mode == Mode::Steer;
	if (key != Key::Toward && key != Key::Away) {
		if (ours) {
			MovementService::End("the key that walks came up", false);
			Stand();
		}
		g_late = Key::None;
		if (key == Key::None) g_doing = Key::None;
		return;
	}
	const bool pressed = (key == Key::Toward ? g_pressed.toward : g_pressed.away) || g_late == key;
	if (ours && !pressed && key == g_doing) return;
	// Something else has the character, pressed after this key: it is waited for.
	if (!pressed && !ours && mode != Mode::Idle) return;
	if (wait && !ours) {
		// An order to walk is lost in the middle of a cast; a fight would go on casting.
		if (pressed) g_late = key;
		if (pressed && mode == Mode::Fight) MovementService::End("a key that walks", false);
		return;
	}
	g_late = Key::None;
	if (!MovementService::Ready()) { g_keys.Drop(); return; }
	if (pressed) ActWatch::Cancel("player took over");
	// What was walking is still on its last order: standing still means stopping it.
	g_moving = g_moving || (mode != Mode::Idle);
	MovementService::End("a key that walks", false);
	MovementService::StartSteer();
	g_walk.Stop();
	g_walker.Stop();
	g_pad.reset(); // it may have been used meanwhile
	if (pressed || key != g_doing || g_session != state.session || g_level != state.level) Begin(key);
	g_doing = key;
	g_session = state.session;
	g_level = state.level;
}

void Look(const Lifecycle& state, uint64_t now) {
	if (g_doing == Key::Toward) Toward(state, now);
	else if (g_doing == Key::Away) Away(state, now);
}

void Drop() {
	g_keys.Drop();
	g_tryUntil = 0;
	g_late = Key::None;
	g_moving = false; // who drops it has stopped the character
}
void Try(Command hold) { g_try = hold; }

std::optional<Position> AwayWay(const Lifecycle& state, const Scene& scene) {
	auto watch = g_watch;
	if (g_doing != Key::Away) watch.Clear();
	Threats(scene, watch, GetTickCount64());
	auto foes = watch.Foes();
	if (foes.empty()) {
		const auto* target = TargetService::Held().Get();
		if (!target || target->loss != CurrentTarget::Loss::None || !target->placed) return std::nullopt;
		foes = {{target->entity.id, target->entity.position, true}};
	}
	const auto way = BackAway::Choose(GroundOf(state, scene), foes, watch.Beyond(), g_doing == Key::Away ? g_course.Last() : nullptr);
	return way ? way->heading : BackAway::Clear(scene.world.player, foes);
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Reset() noexcept {
	Drop();
	g_try = Command::None;
	g_arrows = {};
	g_pressed = {};
	g_doing = Key::None;
	g_moving = false;
	g_walk.Stop();
	g_walker.Stop();
	g_watch.Clear();
	g_course.Start();
}
}
