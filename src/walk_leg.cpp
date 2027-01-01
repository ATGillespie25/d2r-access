#include "walk_leg.h"

#include "async_log.h"
#include "route_start.h"
#include "stopwatch.h"
#include "level_memory.h"
#include "look_cost.h"
#include "native_actions.h"
#include "play_reach.h"
#include "walk_obstacles.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace D2RAccess::WalkLeg {
namespace {
using EntityModel::Entity;
using Play::Distance;
using Play::Margin;
using Play::Steps;
using CollisionWorld::Position;

const D2RL::PluginContext* g_context = nullptr;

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
// GUESS, each of these.
constexpr uint64_t LedLogMs = 3000;     // how often the log says where the map leads
constexpr uint64_t LedPlaceMs = 1000;   // a thing that moves is led to where it was, this long at most
constexpr double LedPlaceDrift = 10;    // and no farther off than this: each new place is a search of the level
constexpr uint64_t RoundLogMs = 1000;   // how often it is worked out, for the log, whom the walk goes round

// GUESS: a way round who stands there is taken when it is no more than this longer than through them. A longer one leads
// so far off that the floor round them is freed, and the shorter one looks open again. Up to them, then: the stall tells
// the player, and the remembered map learns that it is shut.
constexpr int RoundSteps = 60;
constexpr int FightRoundSteps = 10; // GUESS: in a fight they are gone in a moment, and nobody wants to leave it for the other end of a passage

// The host has a running character where it was a moment ago, so an object is walked up to one cell farther than its outermost
// where that costs no more steps than this. Round an object that stands in the way it costs more, and the outermost will do.
constexpr size_t InsideSteps = 2;

StandingUnits::Watch g_units;

std::vector<StandingUnits::Marker> Units(const Entity& target, Round round, bool chase) {
	if (round == Round::Nobody || round == Round::Everyone) return {};
	// In a chase, ground that one of them has just left is open.
	auto units = g_units.Standing(chase ? 0 : StandingUnits::LingerMs);
	const bool living = target.unit <= static_cast<uint8_t>(NativeActions::Unit::Monster);
	std::erase_if(units, [&](const auto& unit) {
		if (round == Round::Monsters && !unit.Monster()) return true;
		// A cell off where it is drawn a unit's marker is its own still, as CollisionWorld::LeftMarkers has it.
		return living && std::max(std::abs(unit.x - target.position.x), std::abs(unit.y - target.position.y)) <= 1;
	});
	return units;
}
}

void Watch(const CollisionWorld::World& world, uint64_t now) { g_units.Note(world, now); }

// Whom the route goes round, by what it would be if they were not there; and whom it leads up to.
void Walk::LogRound(const RouteFinder::Route& route, const CollisionWorld::World& world, Position destination, RouteFinder::Settings settings,
	const std::vector<StandingUnits::Marker>& units, uint64_t now) {
	if (now >= roundLog_ && now - roundLog_ < RoundLogMs) return;
	const auto by = [](const std::vector<Position>& path, const StandingUnits::Marker& unit, double within) {
		return std::ranges::any_of(path, [&](Position at) { return Distance(at, {static_cast<double>(unit.x), static_cast<double>(unit.y)}) <= within; });
	};
	constexpr double Beside = 3, On = 1; // the body's arm on the marker
	std::vector<StandingUnits::Marker> near;
	for (const auto& unit : units)
		if (by(route.path, unit, Beside) && std::ranges::none_of(told_, [&](const auto& told) { return told.x == unit.x && told.y == unit.y; })) near.push_back(unit);
	if (near.empty()) return;
	roundLog_ = now;
	settings.held.clear();
	const auto straight = RouteFinder::FindRoute(world, destination, settings);
	for (const auto& unit : near) {
		const bool through = by(route.path, unit, On);
		if (!through && !by(straight.path, unit, On)) continue;
		told_.push_back(unit);
		const auto stood = static_cast<unsigned long long>(unit.StoodMs());
		if (through) AsyncLog::InfoF(g_context, "[keyboard] walk: up to who stands at %d,%d (%04X, for %llu ms), no way round within %d steps more: %zu steps",
			unit.x, unit.y, unit.flags, stood, settings.throughSteps, route.path.size());
		else AsyncLog::InfoF(g_context, "[keyboard] walk: round who stands at %d,%d (%04X, for %llu ms): %zu steps, %zu through them",
			unit.x, unit.y, unit.flags, stood, route.path.size(), straight.path.size());
	}
}

bool Walk::Led(const Lifecycle& state, const Scene& scene, const Entity& target, int margin, const std::optional<LevelRoute::Area>& border,
	uint64_t now, Position& ahead, size_t& wayCells) {
	const auto* memory = LevelMemory::Remember(state, scene.world);
	if (!memory) return false;
	if (now < ledPlaceAt_ || now - ledPlaceAt_ >= LedPlaceMs || Distance(target.position, ledPlace_) > LedPlaceDrift) {
		ledPlace_ = target.position;
		ledPlaceAt_ = now;
	}
	const auto cells = Play::UsedFrom(target);
	const auto way = border || cells ? LevelMemory::PlanWay(*memory, scene.world.player, border ? *border : LevelRoute::Area::Of(*cells), scene.world.bodyPattern)
		: LevelMemory::PlanWay(*memory, scene.world.player, ledPlace_, margin, scene.world.bodyPattern);
	if (!LevelRoute::Ahead(way.path, scene.grid, ahead)) return false;
	wayCells = way.path.size();
	if (now < ledLog_ || now - ledLog_ >= LedLogMs || way.guess != ledGuess_) {
		ledLog_ = now;
		ledGuess_ = way.guess;
		AsyncLog::InfoF(g_context, "[keyboard] walk: led by the remembered map to %s at %.0f,%.0f: %zu cells from %.0f,%.0f, %s; now to %.0f,%.0f",
			target.name.c_str(), target.position.x, target.position.y, way.path.size(), scene.world.player.x, scene.world.player.y,
			way.guess ? "part of it ground not seen yet" : "all of it seen", ahead.x, ahead.y);
	}
	return true;
}

bool Walk::Takes(const ObjectReach::Cells& cells, Position at, ObjectReach::Spot least) const {
	return Play::SpotOf(cells, at) >= least && std::ranges::none_of(spent_, [&](Position spent) { return Distance(spent, at) < 1; });
}

RouteFinder::Route Walk::ToObject(const CollisionWorld::World& world, Position target, const ObjectReach::Cells& cells, RouteFinder::Settings settings) const {
	using ObjectReach::Spot;
	// On its way to one of them already it is not turned to another.
	if (walker_.Ordered() && Takes(cells, walker_.LastOrder(), Spot::Edge)) {
		settings.ends = {walker_.LastOrder()};
		if (auto route = RouteFinder::FindRoute(world, target, settings); route.reachable && !route.through) return route;
	}
	const auto nearest = [&](Spot least) {
		settings.ends.clear();
		for (int y = cells.minY; y <= cells.maxY; ++y)
			for (int x = cells.minX; x <= cells.maxX; ++x)
				if (const Position at{static_cast<double>(x), static_cast<double>(y)}; Takes(cells, at, least)) settings.ends.push_back(at);
		return settings.ends.empty() ? RouteFinder::Route{} : RouteFinder::FindRoute(world, target, settings);
	};
	auto route = nearest(Spot::Edge);
	// Only the last order has to tell the two apart.
	if (!route.reachable || static_cast<double>(route.path.size()) > AutoWalk::Settings{}.reach) return route;
	auto inside = nearest(Spot::Inside);
	return inside.reachable && inside.through == route.through && inside.path.size() <= route.path.size() + InsideSteps ? std::move(inside) : std::move(route);
}

void Walk::Spend(Position at) {
	spent_.push_back(at);
	walker_.Start();
}

Progress Walk::Advance(const Lifecycle& state, const Scene& scene, const Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border, Round round, uint64_t now) {
	g_units.Note(scene.world, now);
	goal_.reset();
	if (busy_) return Progress::Going;
	const auto cells = border ? std::nullopt : Play::UsedFrom(target);
	if (cells) {
		if (Takes(*cells, scene.world.player, moving_ ? ObjectReach::Spot::Inside : ObjectReach::Spot::Edge)) return Progress::Arrived;
	} else if (Distance(scene.world.player, target.position) <= reach) return Progress::Arrived;
	// On an outermost cell that it was sent to, or that it was on before any order: it has only to come to a stand.
	if (cells && moving_ && (!walker_.Ordered() || Distance(walker_.LastOrder(), scene.world.player) < 1)
		&& Takes(*cells, scene.world.player, ObjectReach::Spot::Edge)) {
		goal_ = Goal{target.unit, target.id};
		return Progress::Going;
	}
	const LookCost::Timer timer(LookCost::Part::Route);
	const int margin = Margin(target);
	RouteFinder::Settings settings;
	settings.layer = round == Round::Everyone ? CollisionWorld::Layer::Movement : CollisionWorld::Layer::Terrain;
	settings.throughSteps = round == Round::Monsters ? FightRoundSteps : RoundSteps;
	settings.arrivalDistance = 0; // a place on the way is walked to, not up to
	const auto units = Units(target, round, chase_);
	for (const auto& unit : units) settings.held.push_back({unit.x, unit.y});
	Position destination = target.position;
	const char* toward = "the thing itself";
	RouteFinder::Route route;
	size_t wayCells = 0;
	double remaining = -1; // the whole walk's steps, for the walker's headway: the route's alone when it gets there
	const bool near = (cells ? Play::UseSteps(scene.grid, target, spent_) : Steps(scene.grid, target.position, margin)) >= 0;
	if (cells && !near && !spent_.empty()) return Progress::OutOfReach;
	if (cells && near) {
		toward = "where it is used from";
		route = ToObject(scene.world, target.position, *cells, settings);
	} else if (!near && Led(state, scene, target, margin, border, now, destination, wayCells)) {
		toward = "the way over the remembered map";
		route = RouteFinder::FindRoute(scene.world, destination, settings);
		remaining = static_cast<double>(wayCells);
	} else {
		const auto guidance = RouteStart::Prepare(scene.world, target.position, LevelMemory::Rooms(state, scene.world), nullptr, margin, &scene.grid);
		if (!guidance.available) return Progress::Unreadable;
		if (guidance.hasWaypoint) {
			destination = guidance.waypoint;
			toward = "the way into the next room";
		} else {
			destination = target.position;
			settings.arrivalDistance = reach;
		}
		route = RouteFinder::FindRoute(guidance.world, destination, settings);
		if (guidance.hasWaypoint) remaining = static_cast<double>(route.path.size()) + Distance(destination, target.position);
	}
	if (route.path.empty()) {
		// No cell the character can reach is nearer the place than its own.
		AsyncLog::InfoF(g_context, "[keyboard] walk: no route from %.0f,%.0f to %.0f,%.0f (%s) for %s at %.0f,%.0f",
			scene.world.player.x, scene.world.player.y, destination.x, destination.y,
			toward, target.name.c_str(), target.position.x, target.position.y);
		return Progress::NoRoute;
	}
	// The orders keep clear of them too. Come up to those the route leads through, it is as if they were not there: they
	// may have moved, and if they have not, the stall tells.
	std::optional<CollisionWorld::World> kept;
	if (!units.empty()) {
		LogRound(route, scene.world, destination, settings, units, now);
		std::vector<WalkObstacles::Cell> taken;
		for (const auto& unit : units) taken.push_back({unit.x, unit.y});
		kept = scene.world;
		WalkObstacles::Stamp(*kept, taken);
		const auto first = route.path.front();
		if (kept->Body(static_cast<int>(first.x), static_cast<int>(first.y), CollisionWorld::Layer::Terrain) != CollisionWorld::State::Open) kept.reset();
		else if (walker_.Ordered() && !AutoWalk::Straight(*kept, scene.world.player, walker_.LastOrder())
			&& AutoWalk::Straight(scene.world, scene.world.player, walker_.LastOrder())) walker_.Renew();
	}
	if (TestMode::On()) NoteStand(scene.world);
	AutoWalk::Settings walking;
	walking.layer = settings.layer;
	if (chase_) walking.headwayMs = 0;
	const auto step = walker_.Tick(kept ? *kept : scene.world, route.path, now, walking, remaining, standing_);
	if (step.event == AutoWalk::Event::Blocked) {
		static constexpr const char* Stalls[] = {"", "no ground covered", "wandering round one spot", "no nearer", "the same order ended short on the same cell again"};
		AsyncLog::InfoF(g_context, "[keyboard] walk: blocked, %s, at %.0f,%.0f, last order %.0f,%.0f, %.0f steps left (%s)",
			Stalls[static_cast<int>(step.stall)], scene.world.player.x, scene.world.player.y,
			walker_.LastOrder().x, walker_.LastOrder().y, remaining >= 0 ? remaining : static_cast<double>(route.path.size()), toward);
		return Progress::Blocked;
	}
	if (step.event == AutoWalk::Event::Order) {
		if (step.stall != AutoWalk::Stall::None && ordered_ && step.order.x == lastOrder_.x && step.order.y == lastOrder_.y && Distance(scene.world.player, orderFrom_) < 1)
			WalkOrders::LogStall(scene.world, step.order);
		ordered_ = true;
		lastOrder_ = step.order;
		orderFrom_ = scene.world.player;
		if (!WalkOrders::Order(by_, state, scene.world, step.order, now)) return Progress::NotTaken;
		if (TestMode::On()) {
			static constexpr const char* Whys[] = {"first", "nearer", "stands", "stall", "lost", "in-the-way"};
			char what[128];
			std::snprintf(what, sizeof(what), "walk order why=%s from=%.0f,%.0f to=%.0f,%.0f steps=%.0f",
				Whys[static_cast<int>(step.why)], scene.world.player.x, scene.world.player.y, step.order.x, step.order.y,
				remaining >= 0 ? remaining : static_cast<double>(route.path.size()));
			Stopwatch::Mark(g_context, what);
			unnoted_ = true;
		}
	}
	goal_ = Goal{target.unit, target.id};
	return Progress::Going;
}

// For measuring: where the character came to stand, once for each order, and, once a place, the game's cells on the way
// it did not go.
void Walk::NoteStand(const CollisionWorld::World& world) {
	if (!standing_ || !unnoted_ || !walker_.Ordered() || Distance(world.player, orderFrom_) < 1) return;
	unnoted_ = false;
	const auto order = walker_.LastOrder();
	const bool cut = Distance(world.player, order) > AutoWalk::Settings{}.stallDistance;
	char what[96];
	std::snprintf(what, sizeof(what), "walk stands at=%.0f,%.0f order=%.0f,%.0f %s",
		world.player.x, world.player.y, order.x, order.y, cut ? "short" : "there");
	Stopwatch::Mark(g_context, what);
	if (cut && Distance(world.player, shortAt_) >= 1) {
		shortAt_ = world.player;
		WalkOrders::LogStall(world, order);
	}
}

std::optional<EntityModel::Entity> FirstPad(const Lifecycle& state, const Scene& scene, const EntityModel::Entity& target) {
	LevelRoute::Pad pad;
	if (!LevelMemory::PadWay(state, scene.world, target, pad)) return std::nullopt;
	return LevelMemory::PadThing(state, scene.entities, pad);
}

void Walk::Attend(BodyState::Body body, bool casting, uint64_t now) {
	busy_ = casting || BodyState::Busy(body);
	standing_ = !busy_ && body == BodyState::Body::Standing;
	moving_ = !busy_ && body == BodyState::Body::Moving;
	if (busy_) walker_.Lose(now);
}

bool NoWay(const Lifecycle& state, const Scene& scene, const Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border) {
	const auto cells = border ? std::nullopt : Play::UsedFrom(target);
	if (cells ? Play::AtThing(target, scene.world.player) : Distance(scene.world.player, target.position) <= reach) return false;
	if (cells ? Play::UseSteps(scene.grid, target) >= 0
		: !border && target.kind != EntityModel::Kind::Room && Steps(scene.grid, target.position, Margin(target)) >= 0) return false;
	return LevelMemory::CutOff(state, scene.world, target, border);
}

bool Walk::Reroute(const Scene& scene, uint64_t now, bool spares) {
	if (!walker_.Ordered()) return false;
	const auto order = walker_.LastOrder();
	std::vector<Position> living;
	for (const auto& entity : scene.entities)
		if (spares && entity.unit <= static_cast<uint8_t>(NativeActions::Unit::Monster) && !entity.immobile) living.push_back(entity.position);
	const size_t added = LevelMemory::NoteRefusal(scene.world, order, now, spares ? &living : nullptr);
	const bool again = added && retries_.Again(scene.world.player);
	AsyncLog::InfoF(g_context, "[keyboard] walk: refused toward %.0f,%.0f from %.0f,%.0f: %zu cells newly shut (%zu kept), %s",
		order.x, order.y, scene.world.player.x, scene.world.player.y, added, LevelMemory::Refusals(),
		again ? "planning again" : added ? "given up" : spares ? "somebody there, or nothing new to plan round" : "nothing new to plan round");
	if (!again) return false;
	walker_.Start();
	rerouted_ = true;
	return true;
}

void Walk::Stop() noexcept {
	walker_.Stop();
	retries_ = {};
	rerouted_ = false;
	goal_.reset();
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
}
