#pragma once

#include "auto_walk.h"
#include "body_state.h"
#include "entity_radar.h"
#include "level_route.h"
#include "play_lifecycle.h"
#include "play_scene.h"
#include "radar.h"
#include "walk_orders.h"
#include "walk_retry.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>

// Walking to a thing however far it is on the level, a leg at a time: over the loaded floor, and past
// it over what the game has shown of the level. There is one, MovementService::Leg, for the walks, the fights and W: whoever
// takes the character starts it. It decides nothing about speech. UI thread only.
namespace D2RAccess::WalkLeg {
using Play::Lifecycle;
using Play::Scene;

void Register(const D2RL::PluginContext* context);

enum class Progress { Going, Arrived, Blocked, NoRoute, Unreadable, NotTaken };

// No way on foot to a thing further off than `reach`: the loaded floor does not
// get to it, and the remembered map shows it cut off.
bool NoWay(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border = std::nullopt);

// Where only teleport pads get to `target`: the first of the way, as a thing to walk to.
std::optional<EntityRadar::Entity> FirstPad(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target);

class Walk {
public:
	// `by`: whose walk it is. `chase`: the thing walks off by itself, so coming no nearer to it for a while is no stall.
	void Start(WalkOrders::By by, bool chase = false) { walker_.Start(); by_ = by; chase_ = chase; goal_.reset(); }
	bool Active() const { return walker_.Active(); }
	// The character cannot act, as last attended to: an order would be dropped.
	bool Busy() const { return busy_; }
	void Stop() noexcept;
	// One leg toward `target`, along the route found over known ground. `border`: the edge to reach, for a
	// border with no crossing known yet. `layer`: whether what stands on the floor is walked round.
	// While the character is busy it goes on and does nothing, an arrival's use included.
	Progress Advance(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target, double reach,
		const std::optional<LevelRoute::Area>& border, Radar::Layer layer, uint64_t now);
	// What the character is about, told at every update: a look alone could miss a short blow. The game drops
	// an order given in the middle of one, and the ground is not to be blamed for that. `casting`: a cast is under
	// way, which `body` hardly shows, and an order is lost to it just the same.
	void Attend(BodyState::Body body, bool casting, uint64_t now);
	// Whether the character, seen at `player`, has come to what the last look was walking to: worth a look at once. Not
	// in the middle of a blow, when it would do nothing.
	bool Reached(Radar::Position player) const { return goal_ && !busy_ && Play::Distance(player, goal_->at) <= goal_->reach; }
	// After Blocked: plans again round the cells the game's refusal is blamed on (WalkObstacles::Refusals),
	// a few times (walk_retry.h); false when the walk is to be said blocked. `spares`: in a fight, where who stands in the
	// way will be gone in a moment, the ground under them is not blamed.
	bool Reroute(const Scene& scene, uint64_t now, bool spares = false);
private:
	bool Led(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target, int margin,
		const std::optional<LevelRoute::Area>& border, uint64_t now, Radar::Position& ahead, size_t& wayCells);
	AutoWalk::Walker walker_;
	Retries retries_;
	struct Goal { Radar::Position at; double reach = 0; };
	std::optional<Goal> goal_; // of the last look that ordered or went on
	WalkOrders::By by_ = WalkOrders::By::Nobody;
	bool chase_ = false;
	bool busy_ = false, standing_ = false; // the character, as last attended to; kept past Stop: it is not the walk's
	bool ordered_ = false;
	Radar::Position orderFrom_, lastOrder_; // where the character stood at the last order, for the log of a stall
	uint64_t ledLog_ = 0, ledPlaceAt_ = 0;
	bool ledGuess_ = false;
	Radar::Position ledPlace_{-1, -1};
};
}
