#include "walk_leg.h"

#include "async_log.h"
#include "beacon.h"
#include "beacon_navigation.h"
#include "level_memory.h"
#include "native_actions.h"
#include "play_reach.h"

#include <vector>

namespace D2RAccess::WalkLeg {
namespace {
using EntityRadar::Entity;
using Play::Distance;
using Play::Margin;
using Play::Steps;
using Radar::Position;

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
constexpr uint64_t LedLogMs = 3000;     // how often the log says where the map leads
constexpr uint64_t LedPlaceMs = 1000;   // a thing that moves is led to where it was, this long at most
constexpr double LedPlaceDrift = 10;    // and no farther off than this: each new place is a search of the level
}

bool Walk::Led(const Lifecycle& state, const Scene& scene, const Entity& target, int margin, const std::optional<LevelRoute::Area>& border,
	uint64_t now, Position& ahead, size_t& wayCells) {
	const auto* memory = LevelMemory::Remember(state, scene.world);
	if (!memory) return false;
	if (now < ledPlaceAt_ || now - ledPlaceAt_ >= LedPlaceMs || Distance(target.position, ledPlace_) > LedPlaceDrift) {
		ledPlace_ = target.position;
		ledPlaceAt_ = now;
	}
	const auto way = border ? LevelMemory::PlanWay(*memory, scene.world.player, *border, scene.world.bodyPattern)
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

Progress Walk::Advance(const Lifecycle& state, const Scene& scene, const Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border, Radar::Layer layer, uint64_t now) {
	goal_.reset();
	if (busy_) return Progress::Going;
	if (Distance(scene.world.player, target.position) <= reach) return Progress::Arrived;
	const int margin = Margin(target);
	Beacon::Settings settings;
	settings.arrivalDistance = reach;
	settings.layer = layer;
	Position destination = target.position;
	const char* toward = "the thing itself";
	Beacon::Route route;
	size_t wayCells = 0;
	double remaining = -1; // the whole walk's steps, for the walker's headway: the route's alone when it gets there
	if (Steps(scene.grid, target.position, margin) < 0 && Led(state, scene, target, margin, border, now, destination, wayCells)) {
		toward = "the way over the remembered map";
		route = Beacon::FindRoute(scene.world, destination, settings);
		remaining = static_cast<double>(wayCells);
	} else {
		const auto guidance = BeaconNavigation::Prepare(scene.world, target.position, LevelMemory::Rooms(state, scene.world), nullptr, margin, &scene.grid);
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
	AutoWalk::Settings walking;
	walking.layer = layer;
	if (chase_) walking.headwayMs = 0;
	const auto step = walker_.Tick(scene.world, route.path, now, walking, remaining, standing_);
	if (step.event == AutoWalk::Event::Blocked) {
		static constexpr const char* Stalls[] = {"", "no ground covered", "wandering round one spot", "no nearer"};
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
	}
	goal_ = Goal{target.position, reach};
	return Progress::Going;
}

std::optional<EntityRadar::Entity> FirstPad(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target) {
	LevelRoute::Pad pad;
	if (!LevelMemory::PadWay(state, scene.world, target, pad)) return std::nullopt;
	return LevelMemory::PadThing(state, scene.entities, pad);
}

void Walk::Attend(BodyState::Body body, bool casting, uint64_t now) {
	busy_ = casting || BodyState::Busy(body);
	standing_ = !busy_ && body == BodyState::Body::Standing;
	if (busy_) walker_.Lose(now);
}

bool NoWay(const Lifecycle& state, const Scene& scene, const Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border) {
	if (Distance(scene.world.player, target.position) <= reach) return false;
	if (!border && target.kind != EntityRadar::Kind::Room && Steps(scene.grid, target.position, Margin(target)) >= 0) return false;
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
	return true;
}

void Walk::Stop() noexcept {
	walker_.Stop();
	retries_ = {};
	goal_.reset();
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
}
