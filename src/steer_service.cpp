#include "steer_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "auto_walk.h"
#include "back_away.h"
#include "blocked_step.h"
#include "border_crossing.h"
#include "combat_service.h"
#include "current_target.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_world.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "steer_hold.h"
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
using SteerHold::Hold;
using SteerHold::Turn;
using SteerKeys::Key;
using WalkLeg::Progress;

// Policy, not game constants.
constexpr uint64_t StepMs = 200;     // how often a held arrow gives its next order
constexpr double Stride = 10;        // how far ahead a held arrow aims, in subtiles
constexpr uint64_t TryMs = 2000;    // how long the console holds a key

const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_try{Command::None};
Key g_tried = Key::None;
uint64_t g_tryUntil = 0;

Hold g_hold; // who has the character, what was said, what is owed
SteerKeys::ArrowGate g_gate;
DirectionFrame::Arrows g_arrows;
bool g_pressed = false; // one of the keys, not told by TookPress yet
uint64_t g_nextStep = 0, g_nextBeside = 0; // an arrow's next order, and its next look for markers beside the character
Position g_pushing{};      // the way a held arrow found no step at its last look; zero when it found one
BlockedStep::Watch g_blocked; // what it says then

// ---- toward ----
std::optional<Entity> g_pad; // the teleport pad that is the first leg of the way to the target
WalkLeg::Walk g_walk;

// ---- away ----
BackAway::Watch g_watch;
BackAway::Course g_course;
AutoWalk::Walker g_walker;

SteerHold::Body BodyNow() {
	const auto move = NativeActions::ReadMoveState();
	return move.read ? SteerHold::BodyOf(move.mode) : SteerHold::Body::Unknown;
}

const char* Name(Key key) { return key == Key::Toward ? "toward" : "away"; }

// The character stands still; the key may be held on.
void Stand() {
	g_walk.Stop();
	g_walker.Stop();
	if (g_hold.Stand()) (void)NativeActions::Halt();
}
// How the hold ended, said once.
void Over(const std::string& text) {
	Stand();
	g_hold.End();
	ScreenReader::Speak(text, true);
}
void NoWay(const Lifecycle& state, const Scene& scene, const Entity& goal, const std::optional<LevelRoute::Area>& border) {
	Stand();
	g_hold.End();
	KnownGroundService::SayNoWay(state, scene.world, goal, border);
}

void Begin(Key key) {
	g_pad.reset();
	g_watch.Clear();
	g_course.Start();
	AsyncLog::InfoF(g_context, "[steer] %s", Name(key));
}

void Unread(uint64_t now) {
	if (g_hold.Unread(now)) Over(Strings::Current().terrainUnavailable);
}

// ---- toward the target ----

void Toward(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	const auto* held = TargetService::Held().Get();
	if (!held) {
		if (g_hold.Untold()) Over(strings.targetMissing);
		else if (!g_hold.Over()) { Stand(); g_hold.End(); }
		return;
	}
	// What the player points at while the key is held is walked to from then on.
	const bool another = g_hold.Follow(held->entity);
	if (another) {
		g_pad.reset();
		g_walk.Stop();
	}
	if (g_hold.Over()) return;
	Scene scene;
	if (!Play::Look(state, scene, held->entity.kind == EntityRadar::Kind::Exit, true,
		Play::Errand{g_pad ? &*g_pad : &held->entity, &held->entity, false, another})) { Unread(now); return; }
	const auto* target = Play::TargetNow(state, scene);
	if (!target) return;
	if (Play::SayAbsent(*target)) { Stand(); g_hold.End(); return; }
	g_hold.Found(target->entity);
	if (g_hold.Names()) {
		TargetService::SayStart(target->entity);
		AsyncLog::InfoF(g_context, "[steer] toward id=%u at=%.0f,%.0f name=%s", target->entity.id, target->entity.position.x,
			target->entity.position.y, target->entity.name.c_str());
	}

	const auto& player = scene.world.player;
	Entity goal = g_pad ? *g_pad : target->entity;
	std::optional<LevelRoute::Area> border;
	if (!g_pad && ZoneTransitions::Crosses(goal)) border = BorderCrossing::Place(state.player, state.session, state.level, scene.world, goal);
	// Unexplored ground is reached by standing in the room, anything else by coming up to it.
	const bool room = goal.category == EntityRadar::Category::UnexploredRoom;
	const auto reachOf = [](const Entity& entity) { return Play::UseReach + Play::HalfFootprint(entity); };
	double reach = room ? 0 : reachOf(goal);
	if (WalkLeg::NoWay(state, scene, goal, reach, border)) {
		const auto first = g_pad ? std::nullopt : WalkLeg::FirstPad(state, scene, goal);
		if (!first) { NoWay(state, scene, goal, border); return; }
		g_pad = goal = *first;
		g_walk.Stop();
		border.reset();
		reach = reachOf(goal);
	}
	const bool inside = room && !g_pad && std::abs(player.x - goal.position.x) < goal.halfSize.x && std::abs(player.y - goal.position.y) < goal.halfSize.y;
	switch (g_hold.Near(goal, inside ? 0 : Distance(player, goal.position), reach)) {
	case SteerKeys::Arrival::Step::Stay: Stand(); return;
	case SteerKeys::Arrival::Step::Arrived:
		Stand();
		AsyncLog::InfoF(g_context, "[steer] arrived at %.0f,%.0f", player.x, player.y);
		ScreenReader::Speak(Format(strings.walkArrived, Play::NameOf(goal).c_str()), true);
		// A place is done with once reached; a border is, only once crossed.
		if (!g_pad && !ZoneTransitions::Crosses(goal) && CurrentTarget::DoneOnArrival(goal)) {
			TargetService::Finish(goal, "reached");
			g_hold.End();
		}
		return;
	case SteerKeys::Arrival::Step::Walk: break;
	}
	if (g_hold.Busy()) { g_hold.Seen(); return; } // an order would be dropped, and the ground blamed for it
	// One that walks off itself keeps its distance: that is no stall of the walk.
	if (!g_walk.Active()) g_walk.Start(goal.kind == EntityRadar::Kind::Enemy || goal.kind == EntityRadar::Kind::Player);
	g_hold.Ordered();
	const auto progress = g_walk.Advance(state, scene, goal, reach, border, Radar::Layer::Terrain, now);
	if (progress != Progress::Unreadable) g_hold.Seen();
	switch (progress) {
	case Progress::Blocked:
		if (g_walk.Reroute(scene, now)) ScreenReader::Speak(strings.walkGoingRound, true);
		else Over(Format(strings.walkBlocked, Play::NameOf(goal).c_str()));
		break;
	case Progress::NoRoute:    NoWay(state, scene, goal, border); break;
	case Progress::NotTaken:   Over(strings.actionsUnavailable); break;
	case Progress::Unreadable: Unread(now); break;
	case Progress::Arrived:
	case Progress::Going:      break;
	}
}

// ---- away from the enemies ----

// Refused ground stays shut to it, and ground not known is open: who runs from a fight is not held back.
constexpr Play::Errand Fleeing{.retreat = true};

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
	// Enemies that could not be read are not enemies gone: the last order stands meanwhile.
	if (!Play::Look(state, scene, false, false, Fleeing) || !scene.read) { Unread(now); return; }
	Threats(scene, g_watch, now);
	auto foes = g_watch.Foes();
	const auto* target = TargetService::Held().Get();
	const auto from = g_hold.Flee(!foes.empty(), target ? &target->entity : nullptr);
	if (from != Hold::From::Target) g_hold.Seen(); // else only once the target has been looked at too
	switch (from) {
	case Hold::From::Enemies:   break;
	case Hold::From::Again:     g_course.Start(); break; // the way is said again
	case Hold::From::Nothing:   return;
	case Hold::From::NoEnemies: Over(strings.targetNone); return;
	case Hold::From::Target:
		if (!Play::Look(state, scene, target->entity.kind == EntityRadar::Kind::Exit, true, Fleeing) || !scene.read) { Unread(now); return; }
		g_hold.Seen();
		target = Play::TargetNow(state, scene);
		if (!target) return;
		if (Play::SayAbsent(*target)) { Stand(); g_hold.End(); return; }
		foes = {{target->entity.id, target->entity.position, true}};
		break;
	}
	if (g_hold.Waits(now)) return;
	const auto step = g_course.Look(GroundOf(state, scene), foes, g_watch.Beyond(), now);
	if (step.say == BackAway::Course::Say::Cornered) Cornered(scene);
	if (step.say == BackAway::Course::Say::Direction) {
		AsyncLog::InfoF(g_context, "[steer] away from %zu enemies at %.0f,%.0f: to %.0f,%.0f, %.1f farther", foes.size(), scene.world.player.x,
			scene.world.player.y, step.way->goal.x, step.way->goal.y, step.way->gain);
		// The first answers the key; a turn on the way lets what is being said finish.
		ScreenReader::Speak(SpokenDirection::Of(step.way->heading, strings), g_hold.Answers());
	}
	if (!step.way) { Stand(); return; }
	if (g_hold.Busy()) return; // an order would be dropped, and the ground blamed for it
	if (!g_walker.Active()) g_walker.Start();
	AutoWalk::Settings walking;
	walking.layer = Radar::Layer::Movement;
	walking.headwayMs = 0; // there is no end to come nearer to
	const auto walked = g_walker.Tick(scene.world, step.way->leg, now, walking, -1, g_hold.Standing());
	g_hold.At(scene.world.player);
	if (walked.event == AutoWalk::Event::Blocked) {
		// The game would not walk there: another way is looked for round it.
		const size_t shut = LevelMemory::NoteRefusal(scene.world, g_walker.LastOrder(), now);
		AsyncLog::InfoF(g_context, "[steer] away: refused toward %.0f,%.0f from %.0f,%.0f, %zu cells newly shut", g_walker.LastOrder().x, g_walker.LastOrder().y,
			scene.world.player.x, scene.world.player.y, shut);
		g_walker.Start();
		switch (g_hold.Refused(scene.world.player, shut > 0, now)) {
		case Hold::Refusal::Round:    break;
		case Hold::Refusal::Cornered: Cornered(scene); break;
		case Hold::Refusal::Stand:    Stand(); break;
		}
	} else if (walked.event == AutoWalk::Event::Order) {
		g_hold.Ordered();
		if (!WalkOrders::Order(state, scene.world, walked.order, now)) { Over(strings.actionsUnavailable); Drop(); }
	}
}

// ---- the arrows ----

// The push into a wall, refused by the mod since the game is given no order to refuse:
// the wall bump and the radar's wall ahead hear it as they hear the stick's.
void Push(Position heading) { WallSlideService::CountRefusal(static_cast<float>(heading.x), static_cast<float>(heading.y)); }

// "Blocked, up", once per wall. A creature in the way is said the same.
void SayBlocked(const Radar::World& world, Position heading, bool step, SteerHold::Body body) {
	const auto say = g_blocked.See({.heading = heading, .player = world.player, .session = world.session, .level = world.level,
		.step = step, .quiet = body == SteerHold::Body::Busy});
	if (say == BlockedStep::Say::Nothing) return;
	const auto& strings = Strings::Current();
	const auto text = Format(strings.walkBlocked, SpokenDirection::Of(heading, strings));
	AsyncLog::InfoF(g_context, "[steer] arrows: no step at %.0f,%.0f level %d -> %s", world.player.x, world.player.y, world.level, text.c_str());
	ScreenReader::Speak(text, say == BlockedStep::Say::Answer);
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
	const auto body = BodyNow();
	if (body == SteerHold::Body::Down) return false; // an arrow still held when the player died
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return false;
	// As far that way as the body walks straight, so a wall stops the walk at the wall.
	for (double reach = Stride; reach >= 1; reach -= 1) {
		const Position aim{std::round(world.player.x + heading.x * reach), std::round(world.player.y + heading.y * reach)};
		if (Distance(aim, world.player) < 1 || !AutoWalk::Straight(world, world.player, aim)) continue;
		(void)WalkOrders::Order(state, world, aim, now);
		SayBlocked(world, heading, true, body);
		return true;
	}
	// No step that way at all: a marker left beside the character is one of
	// the things that does it, and no order is given here for the game to refuse.
	// The bump's own contact test keeps a creature in the way silent: only terrain thuds.
	g_pushing = heading;
	Push(heading);
	SayBlocked(world, heading, false, body);
	if (now >= g_nextBeside) {
		g_nextBeside = now + WalkOrders::StuckMs;
		WalkOrders::TakeOffMarkers(state, world, true);
	}
	return false;
}

// Who has the character, as the arrows see it. A walk carried on past a border has it between two levels too.
SteerHold::Owner OwnerNow() {
	const Mode mode = MovementService::CurrentMode();
	if (mode == Mode::Steer) return SteerHold::Owner::Hold;
	if (!MovementService::Underway()) return SteerHold::Owner::Nobody;
	return MovementService::ArrowsEnd(mode, CombatService::WalkingUp()) ? SteerHold::Owner::Other : SteerHold::Owner::Fight;
}
}

DirectionFrame::Arrows Count(DirectionFrame::Arrows down, bool plays) { return g_gate.Pass(down, plays); }

bool Arrows(const Lifecycle& state, bool casting, uint64_t now) {
	if (!NativeActions::Available()) return false;
	const auto turn = g_hold.Arrows({.owner = OwnerNow(), .owes = ActWatch::Owes(), .casting = casting, .ms = now});
	if (turn == SteerHold::Arrow::Wait) return false;
	ActWatch::Cancel("player took over");
	if (turn == SteerHold::Arrow::TakeOver) MovementService::End("arrow key", MovementService::CurrentMode() == Mode::Steer);
	return Step(state, now);
}

void Pressed(Command command) {
	switch (command) {
	case Command::Act: case Command::ActInPlace: case Command::WalkToTarget: case Command::Explore: case Command::Retreat: g_hold.Order(); break;
	default: break;
	}
}

bool Ordered() { return ActWatch::Owes() || OwnerNow() == SteerHold::Owner::Other; }

bool ArrowsTurn(DirectionFrame::Arrows arrows, Play::Requests& requests, bool inPlay, uint64_t now) {
	SteerKeys::Held::Keys down{.toward = requests.Held(Command::Toward), .away = requests.Held(Command::Away)};
	SteerKeys::Held::Keys pressed{.toward = requests.TakeBegun(Command::Toward), .away = requests.TakeBegun(Command::Away)};
	if (!inPlay) {
		g_arrows = {};
		g_pressed = false;
		g_blocked.Release();
		// Else the character runs on to the last order, blind to what is there, behind the menu.
		if (g_hold.Leave(MovementService::CurrentMode() == Mode::Steer)) (void)NativeActions::Halt();
		return false;
	}
	if (const Command hold = g_try.exchange(Command::None); hold != Command::None) {
		g_tried = hold == Command::Toward ? Key::Toward : Key::Away;
		g_tryUntil = now + TryMs;
		(g_tried == Key::Toward ? pressed.toward : pressed.away) = true;
	}
	if (now < g_tryUntil) (g_tried == Key::Toward ? down.toward : down.away) = true;
	const auto heading = DirectionFrame::Heading(arrows);
	down.arrows = heading.x != 0 || heading.y != 0; // two that cancel out ask for nothing
	if (!down.arrows) g_blocked.Release();
	pressed.arrows = down.arrows && ((arrows.up && !g_arrows.up) || (arrows.right && !g_arrows.right)
		|| (arrows.down && !g_arrows.down) || (arrows.left && !g_arrows.left));
	g_arrows = arrows;
	g_pressed = g_pressed || pressed.toward || pressed.away || pressed.arrows;
	return g_hold.Update(down, pressed) == Key::Arrows;
}

void Take(const Lifecycle& state, bool casting, uint64_t now) {
	const Mode mode = MovementService::CurrentMode();
	const auto owner = mode == Mode::Idle ? SteerHold::Owner::Nobody : mode == Mode::Steer ? SteerHold::Owner::Hold
		: mode == Mode::Fight && !CombatService::Striking() ? SteerHold::Owner::Fight : SteerHold::Owner::Other;
	const auto body = BodyNow();
	const auto turn = g_hold.Take({.owner = owner, .body = body, .owes = ActWatch::Owes(), .casting = casting,
		.ms = now, .session = state.session, .level = state.level});
	// Whoever walks: whatever was ordered is lost to a blow, however short.
	g_walk.Attend(body, now);
	// A cast hardly shows on the character (cast_sign.h), and an order given in the middle of one is lost just the same.
	MovementService::Attend(casting ? SteerHold::Body::Busy : body, now);
	CombatService::Attend(casting ? SteerHold::Body::Busy : body, now);
	if (g_hold.Busy()) {
		g_walker.Lose(now);
		WalkOrders::Dropped();
	}
	switch (turn.what) {
	case Turn::Do::Nothing: return;
	case Turn::Do::CutFight: MovementService::End("a key that walks", false); return;
	case Turn::Do::Look:    MovementService::StartSteer(); return; // due in this update
	case Turn::Do::LetGo:
		MovementService::End(body == SteerHold::Body::Down ? "the player died" : "the key that walks came up", false);
		Stand();
		return;
	case Turn::Do::Take: break;
	}
	if (!MovementService::Ready()) { Drop(); return; }
	if (turn.pressed) {
		ActWatch::Cancel("player took over");
		Tutorial::Carried(g_hold.Doing() == Key::Toward ? Command::Toward : Command::Away);
	}
	MovementService::End("a key that walks", false);
	MovementService::StartSteer();
	g_walk.Stop();
	g_walker.Stop();
	g_pad.reset(); // it may have been used meanwhile
	if (turn.begin) Begin(g_hold.Doing());
}

void Look(const Lifecycle& state, uint64_t now) {
	if (g_hold.Doing() == Key::Toward) Toward(state, now);
	else if (g_hold.Doing() == Key::Away) Away(state, now);
}

bool TookPress() { return std::exchange(g_pressed, false); }

void Drop() {
	g_hold.Drop();
	g_tryUntil = 0;
}
bool GaveBack() { return g_hold.GaveBack(); }
void Try(Command hold) { g_try = hold; }

std::optional<Position> AwayWay(const Lifecycle& state, const Scene& scene) {
	auto watch = g_watch;
	if (g_hold.Doing() != Key::Away) watch.Clear();
	Threats(scene, watch, GetTickCount64());
	auto foes = watch.Foes();
	if (foes.empty()) {
		const auto* target = TargetService::Held().Get();
		if (!target || target->loss != CurrentTarget::Loss::None || !target->placed) return std::nullopt;
		foes = {{target->entity.id, target->entity.position, true}};
	}
	const auto way = BackAway::Choose(GroundOf(state, scene), foes, watch.Beyond(), g_hold.Doing() == Key::Away ? g_course.Last() : nullptr);
	return way ? way->heading : BackAway::Clear(scene.world.player, foes);
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Reset() noexcept {
	Drop();
	g_try = Command::None;
	g_arrows = {};
	g_blocked = {};
	g_gate = {};
	(void)g_hold.Leave(false);
	g_walk.Stop();
	g_walker.Stop();
	g_watch.Clear();
	g_course.Start();
}
}
