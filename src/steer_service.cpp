#include "steer_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "auto_walk.h"
#include "away_course.h"
#include "blocked_step.h"
#include "body_state.h"
#include "border_crossing.h"
#include "combat_service.h"
#include "current_target.h"
#include "jump_service.h"
#include "kill_notice.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_status.h"
#include "native_world.h"
#include "news.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "steer_hold.h"
#include "target_service.h"
#include "tutorial.h"
#include "walk_leg.h"
#include "walk_obstacles.h"
#include "walk_orders.h"
#include "wall_slide_service.h"
#include "zone_transitions.h"

#include <windows.h>
#include <atomic>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::SteerService {
namespace {
using EntityModel::Entity;
using MovementService::Mode;
using Play::Command;
using Play::Distance;
using Play::Format;
using Play::Scene;
using CollisionWorld::Position;
using SteerHold::Hold;
using SteerHold::Turn;
using SteerKeys::Key;
using WalkLeg::Progress;
using WalkOrders::By;

// Policy, not game constants.
constexpr uint64_t StepMs = 200;     // GUESS: how often a held arrow gives its next order
constexpr double Stride = 10;        // GUESS: how far ahead a held arrow aims, in subtiles
constexpr uint64_t TryMs = 2000;    // GUESS: how long the console holds a key

const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_try{Command::None};
Key g_tried = Key::None;
uint64_t g_tryUntil = 0;

Hold g_hold; // who has the character, what was said, what is owed
SteerKeys::ArrowGate g_gate;
DirectionFrame::Arrows g_arrows;
bool g_pressed = false; // one of the keys, not told by TookPress yet
uint64_t g_nextStep = 0, g_nextBeside = 0; // an arrow's next order, and its next look for markers beside the character
BlockedStep::Watch g_blocked; // what it says then

// ---- toward ----
std::optional<Entity> g_pad; // the teleport pad that is the first leg of the way to the target

// ---- away ----
BackAway::Watch g_watch;
BackAway::Course g_course;
AutoWalk::Walker g_walker;
std::optional<Entity> g_through;  // the enemy to cut through, as last read
Position g_at;                    // the player at the last look
BackAway::Out g_out = BackAway::Out::Open; // the answer last logged
uint32_t g_logged = 0;            // and its enemy

const char* Name(Key key) { return key == Key::Toward ? "toward" : "away"; }

// The character stands still; the key may be held on.
void Stand() {
	MovementService::Leg().Stop();
	g_walker.Stop();
	(void)WalkOrders::Stand(By::Hold);
}
// `asked`: it answers the key; else it waits its turn.
void Say(const std::string& text, bool asked) {
	if (asked) ScreenReader::Speak(text, true);
	else News::Note(News::Kind::Outcome, text);
}
// How the hold ended, said once.
void Over(const std::string& text, bool asked = false) {
	Stand();
	g_hold.End();
	Say(text, asked);
}
void NoWay(const Lifecycle& state, const Scene& scene, const Entity& goal, const std::optional<LevelRoute::Area>& border) {
	Stand();
	g_hold.End();
	KnownGroundService::SayNoWay(state, scene.world, goal, border, false);
}

void Begin(Key key) {
	g_pad.reset();
	g_watch.Clear();
	g_course.Start();
	g_through.reset();
	g_out = BackAway::Out::Open;
	g_logged = 0;
	AsyncLog::InfoF(g_context, "[steer] %s", Name(key));
}

void Unread(uint64_t now) {
	if (g_hold.Unread(now)) Over(Strings::Current().worldUnread);
}

// ---- toward the target ----

void Toward(const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	auto& leg = MovementService::Leg();
	const auto* held = TargetService::Held().Get();
	if (!held) {
		if (g_hold.Untold()) Over(strings.targetMissing, true);
		else if (!g_hold.Over()) { Stand(); g_hold.End(); }
		return;
	}
	// What the player points at while the key is held is walked to from then on.
	const bool another = g_hold.Follow(held->entity, held->source == CurrentTarget::Source::Pack);
	if (another) {
		g_pad.reset();
		leg.Stop();
	}
	if (g_hold.Over()) return;
	Scene scene;
	if (!Play::Look(state, scene, held->entity.kind == EntityModel::Kind::Exit, true,
		Play::Errand{g_pad ? &*g_pad : &held->entity, &held->entity, false, another})) { Unread(now); return; }
	const auto* target = Play::TargetNow(state, scene);
	if (!target) return;
	if (Play::SayAbsent(*target, another)) { Stand(); g_hold.End(); return; }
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
	const bool room = goal.category == EntityModel::Category::UnexploredRoom;
	const auto reachOf = [](const Entity& entity) { return Play::UseReach + Play::HalfFootprint(entity); };
	double reach = room ? 0 : reachOf(goal);
	if (WalkLeg::NoWay(state, scene, goal, reach, border)) {
		const auto first = g_pad ? std::nullopt : WalkLeg::FirstPad(state, scene, goal);
		if (!first) { NoWay(state, scene, goal, border); return; }
		g_pad = goal = *first;
		leg.Stop();
		border.reset();
		reach = reachOf(goal);
	}
	const bool inside = room && !g_pad && std::abs(player.x - goal.position.x) < goal.halfSize.x && std::abs(player.y - goal.position.y) < goal.halfSize.y;
	switch (g_hold.Near(goal, inside ? 0 : Distance(player, goal.position), reach)) {
	case SteerKeys::Arrival::Step::Stay: Stand(); return;
	case SteerKeys::Arrival::Step::Arrived:
		Stand();
		AsyncLog::InfoF(g_context, "[steer] arrived at %.0f,%.0f", player.x, player.y);
		TargetService::NoteOutcome(goal, strings.walkArrived);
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
	if (!leg.Active()) leg.Start(By::Hold, goal.kind == EntityModel::Kind::Enemy || goal.kind == EntityModel::Kind::Player);
	const auto progress = leg.Advance(state, scene, goal, reach, border, WalkLeg::Round::Standing, now);
	if (progress != Progress::Unreadable) g_hold.Seen();
	switch (progress) {
	case Progress::Blocked:
		if (leg.Reroute(scene, now)) Say(strings.walkGoingRound, false);
		else {
			Stand();
			g_hold.End();
			TargetService::NoteOutcome(goal, strings.walkBlocked);
		}
		break;
	case Progress::NoRoute:    NoWay(state, scene, goal, border); break;
	case Progress::NotTaken:   Over(strings.refused); break;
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
	for (const auto& entity : scene.entities) if (entity.kind == EntityModel::Kind::Enemy) alive.push_back(entity.id);
	watch.Look(scene.world.player, seen, alive, now);
}

// What cutting through each would cost, more for a champion, unique or boss, less for one already hurt; and by what name it is told.
void Describe(const Scene& scene, std::vector<BackAway::Foe>& foes) {
	for (auto& foe : foes)
		for (const auto& entity : scene.entities)
			if (entity.kind == EntityModel::Kind::Enemy && entity.id == foe.id) {
				foe.tough = (KillNotice::Elite(entity) ? 3.0 : 1.0) * (0.5 + NativeStatus::MonsterLife(entity.id).value_or(100) / 200.0);
				foe.name = std::hash<std::string>{}(Play::RankedName(entity));
			}
}

BackAway::Ground GroundOf(const Lifecycle& state, const Scene& scene) {
	const auto* graph = LevelMemory::Rooms(state);
	return {scene.world, scene.grid, graph ? &graph->rooms : nullptr, KnownGroundService::SeenBefore(state, scene.world.player)};
}

// S has nowhere to go: said once until the player has got away from there.
void Cornered(const Scene& scene) {
	Stand();
	AsyncLog::InfoF(g_context, "[steer] away: nowhere to go from %.0f,%.0f, %zu enemies", scene.world.player.x, scene.world.player.y, g_watch.Foes().size());
	Say(Strings::Current().awayBlocked, g_hold.Answers());
}

// "Surrounded, Fallen" or "Blocked, Fallen", and the next Tab names that one: only once it is to be heard.
std::string CutWords(const Lifecycle& state, uint32_t through, bool around) {
	const auto& strings = Strings::Current();
	const char* format = around ? strings.awaySurrounded : strings.walkBlocked;
	if (!g_through || g_through->id != through) return around ? Phrase::Bare(format) : std::string(strings.awayBlocked);
	TargetService::Named(*g_through);
	JumpService::Offer(state, through, g_at);
	return Play::Format(format, Play::RankedName(*g_through).c_str());
}
// Says whom to cut through, at once to answer the key, else as it then is when nothing else is being said.
void TellCut(const Lifecycle& state) {
	const auto words = [state]() -> std::string {
		const auto* found = g_course.Last();
		return found && found->out == BackAway::Out::Cut ? CutWords(state, found->through, found->around) : std::string{};
	};
	if (g_hold.Answers()) ScreenReader::Speak(words(), true);
	else News::Note({.kind = News::Kind::Outcome, .words = words});
}
// What the look found: a line in the log for each change of it, and the offer to Tab ends with a way.
void Note(const Scene& scene, size_t foes) {
	const auto& found = *g_course.Last();
	if (found.way) JumpService::Withdraw();
	if (found.out == BackAway::Out::Cut) {
		g_through.reset();
		for (const auto& entity : scene.entities)
			if (entity.kind == EntityModel::Kind::Enemy && entity.id == found.through) g_through = entity;
	}
	if (found.out == g_out && found.through == g_logged) return;
	g_out = found.out;
	g_logged = found.through;
	constexpr const char* Names[] = {"open", "gap", "cut", "shut"};
	AsyncLog::InfoF(g_context, "[steer] away: %s, %zu enemies, through id=%u around=%d, tightest %.1f", Names[static_cast<size_t>(found.out)], foes,
		found.through, found.around ? 1 : 0, found.tightest);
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
	case Hold::From::NoEnemies:
		Stand();
		if (g_hold.Answers()) KillNotice::SayNone();
		else KillNotice::NoteNone();
		g_hold.End();
		return;
	case Hold::From::Target:
		if (!Play::Look(state, scene, target->entity.kind == EntityModel::Kind::Exit, true, Fleeing) || !scene.read) { Unread(now); return; }
		g_hold.Seen();
		target = Play::TargetNow(state, scene);
		if (!target) return;
		if (Play::SayAbsent(*target, g_hold.Answers())) { Stand(); g_hold.End(); return; }
		foes = {{target->entity.id, target->entity.position, true}};
		break;
	}
	if (g_hold.Waits(now)) return;
	Describe(scene, foes);
	g_at = scene.world.player;
	const auto step = g_course.Look(GroundOf(state, scene), foes, g_watch.Beyond(), now, BodyState::Now().body == BodyState::Body::Moving);
	Note(scene, foes.size());
	if (step.instead) JumpService::OfferInstead(step.through);
	if (step.say == BackAway::Course::Say::Shut) Cornered(scene);
	if (step.say == BackAway::Course::Say::Cut) TellCut(state);
	// The run is heard, and is the key's answer: what is said after it cuts in on nothing.
	if (g_course.Last()->out == BackAway::Out::Gap) (void)g_hold.Answers();
	if (step.say == BackAway::Course::Say::Direction) {
		AsyncLog::InfoF(g_context, "[steer] away from %zu enemies at %.0f,%.0f: to %.0f,%.0f, %.1f farther", foes.size(), scene.world.player.x,
			scene.world.player.y, step.way->goal.x, step.way->goal.y, step.way->gain);
		// The first answers the key; a turn on the way lets what is being said finish.
		Say(SpokenDirection::Of(step.way->heading, strings), g_hold.Answers());
	}
	if (!step.way) { Stand(); return; }
	if (g_hold.Busy()) return; // an order would be dropped, and the ground blamed for it
	if (!g_walker.Active()) g_walker.Start();
	AutoWalk::Settings walking;
	walking.layer = CollisionWorld::Layer::Movement;
	walking.headwayMs = 0; // there is no end to come nearer to
	walking.againBlocks = false; // nor one order to come round to: it has its own refusals
	walking.atOnce = false;
	const auto walked = g_walker.Tick(scene.world, step.way->leg, now, walking, -1, g_hold.Standing());
	g_hold.At(scene.world.player);
	if (walked.event == AutoWalk::Event::Blocked) {
		// The game would not walk there: another way is looked for round it. Where somebody who walks stands in the
		// way, no ground is shut for it, and the next look decides.
		std::vector<Position> living;
		for (const auto& entity : scene.entities)
			if (entity.unit <= static_cast<uint8_t>(NativeActions::Unit::Monster) && !entity.immobile) living.push_back(entity.position);
		const bool somebody = WalkObstacles::SomebodyThere(scene.world, g_walker.LastOrder(), living);
		const size_t shut = LevelMemory::NoteRefusal(scene.world, g_walker.LastOrder(), now, &living);
		AsyncLog::InfoF(g_context, "[steer] away: refused toward %.0f,%.0f from %.0f,%.0f, %zu cells newly shut", g_walker.LastOrder().x, g_walker.LastOrder().y,
			scene.world.player.x, scene.world.player.y, shut);
		g_walker.Start();
		switch (g_hold.Refused(scene.world.player, shut > 0 || somebody, now)) {
		case Hold::Refusal::Round:    break;
		case Hold::Refusal::Cornered: Cornered(scene); break;
		case Hold::Refusal::Stand:    Stand(); break;
		}
	} else if (walked.event == AutoWalk::Event::Order) {
		if (!WalkOrders::Order(By::Hold, state, scene.world, walked.order, now)) { Over(strings.refused); Drop(); }
	}
}

// ---- the arrows ----

// "Blocked, up", once per wall. A creature in the way is said the same.
void SayBlocked(const CollisionWorld::World& world, Position heading, bool step, BodyState::Body body) {
	const auto say = g_blocked.See({.heading = heading, .player = world.player, .session = world.session, .level = world.level,
		.step = step, .quiet = BodyState::Busy(body)});
	if (say == BlockedStep::Say::Nothing) return;
	const auto& strings = Strings::Current();
	const auto text = Format(strings.walkBlocked, SpokenDirection::Of(heading, strings));
	AsyncLog::InfoF(g_context, "[steer] arrows: no step at %.0f,%.0f level %d -> %s", world.player.x, world.player.y, world.level, text.c_str());
	Say(text, say == BlockedStep::Say::Answer);
}

void Step(const Lifecycle& state, uint64_t now) {
	const Position heading = DirectionFrame::Heading(g_arrows);
	if (now < g_nextStep) return;
	g_nextStep = now + StepMs;
	const auto body = BodyState::Now().body;
	if (body == BodyState::Body::Down) return; // an arrow still held when the player died
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	// As far that way as the body walks straight, so a wall stops the walk at the wall.
	for (double reach = Stride; reach >= 1; reach -= 1) {
		const Position aim{std::round(world.player.x + heading.x * reach), std::round(world.player.y + heading.y * reach)};
		if (Distance(aim, world.player) < 1 || !AutoWalk::Straight(world, world.player, aim)) continue;
		(void)WalkOrders::Order(By::Arrows, state, world, aim, now);
		SayBlocked(world, heading, true, body);
		return;
	}
	// No step that way at all: a marker left beside the character is one of
	// the things that does it, and no order is given here for the game to refuse.
	SayBlocked(world, heading, false, body);
	if (now >= g_nextBeside) {
		g_nextBeside = now + WalkOrders::StuckMs;
		WalkOrders::TakeOffMarkers(state, world, true);
	}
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

void Arrows(const Lifecycle& state, bool casting, uint64_t now) {
	if (!NativeActions::Available()) return;
	const auto turn = g_hold.Arrows({.owner = OwnerNow(), .owes = ActWatch::Owes(), .casting = casting, .ms = now});
	if (turn == SteerHold::Arrow::Wait) return;
	ActWatch::CancelForWalk("player took over");
	if (turn == SteerHold::Arrow::TakeOver) MovementService::End("arrow key", MovementService::CurrentMode() == Mode::Steer);
	Step(state, now);
}

void Pressed(Command command) {
	switch (command) {
	case Command::Act: case Command::ActInPlace: case Command::WalkToTarget: case Command::Explore: case Command::Retreat: g_hold.Order(); break;
	default: break;
	}
}

bool ArrowsTurn(DirectionFrame::Arrows arrows, Play::Requests& requests, bool inPlay, uint64_t now) {
	SteerKeys::Held::Keys down{.toward = requests.Held(Command::Toward), .away = requests.Held(Command::Away)};
	SteerKeys::Held::Keys pressed{.toward = requests.TakeBegun(Command::Toward), .away = requests.TakeBegun(Command::Away)};
	if (!inPlay) {
		g_arrows = {};
		g_pressed = false;
		g_blocked.Release();
		// Else the character runs on to the last order, blind to what is there, behind the menu.
		g_hold.Leave();
		if (MovementService::CurrentMode() == Mode::Steer) (void)WalkOrders::Stand(By::Hold);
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
	const auto body = BodyState::Now().body;
	const auto turn = g_hold.Take({.owner = owner, .body = body, .owes = ActWatch::Owes(), .casting = casting,
		.ms = now, .session = state.session, .level = state.level});
	// Whoever walks: whatever was ordered is lost to a blow, however short.
	MovementService::Attend(casting, now);
	if (body == BodyState::Body::Down) WalkOrders::Overtaken(); // nobody is stopped who died on the way
	if (g_hold.Busy()) {
		g_walker.Lose(now);
		WalkOrders::Dropped();
	}
	switch (turn.what) {
	case Turn::Do::Nothing: return;
	case Turn::Do::CutFight:
		ActWatch::CancelForWalk("player took over");
		MovementService::End("a key that walks", false);
		return;
	case Turn::Do::Look:    MovementService::StartSteer(); return; // due in this update
	case Turn::Do::LetGo:
		MovementService::End(body == BodyState::Body::Down ? "the player died" : "the key that walks came up", false);
		Stand();
		return;
	case Turn::Do::Take: break;
	}
	if (!MovementService::Ready()) { Drop(); return; }
	// This walk is the next order: what comes of the one before is no longer waited for.
	ActWatch::CancelForWalk(turn.pressed ? "player took over" : "replaced");
	if (turn.pressed) Tutorial::Carried(g_hold.Doing() == Key::Toward ? Command::Toward : Command::Away);
	MovementService::End("a key that walks", false);
	MovementService::StartSteer();
	if (turn.claims || WalkOrders::Walking() != By::Nobody) WalkOrders::Claim(By::Hold);
	MovementService::Leg().Stop();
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
	// An ordinary way alone gives its heading: through a gap or to an enemy in the way, a hop goes straight over them.
	const auto* last = g_hold.Doing() == Key::Away ? g_course.Last() : nullptr;
	const auto way = BackAway::Choose(GroundOf(state, scene), foes, watch.Beyond(), last && last->out == BackAway::Out::Open ? &*last->way : nullptr);
	return way ? way->heading : BackAway::Clear(scene.world.player, foes);
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Reset() noexcept {
	Drop();
	g_try = Command::None;
	g_arrows = {};
	g_blocked = {};
	g_gate = {};
	g_hold.Leave();
	g_walker.Stop();
	g_watch.Clear();
	g_course.Start();
}
}
