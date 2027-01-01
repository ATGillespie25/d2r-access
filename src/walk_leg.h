#pragma once

#include "auto_walk.h"
#include "route_finder.h"
#include "body_state.h"
#include "entity_model.h"
#include "level_route.h"
#include "play_lifecycle.h"
#include "play_scene.h"
#include "collision_world.h"
#include "standing_units.h"
#include "walk_orders.h"
#include "walk_retry.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

// Walking to a thing however far it is on the level, a leg at a time: over the loaded floor, and past
// it over what the game has shown of the level. There is one, MovementService::Leg, for the walks, the fights and W: whoever
// takes the character starts it. It decides nothing about speech. UI thread only.
namespace D2RAccess::WalkLeg {
using Play::Lifecycle;
using Play::Scene;

void Register(const D2RL::PluginContext* context);

// A look at the level as read, whoever walks: who stands still on it is known before a walk sets out.
void Watch(const CollisionWorld::World& world, uint64_t now);

// Who a walk goes round before it has run into them (StandingUnits). Never the thing walked to. Monsters and Standing are
// those that stand still; Everyone, who moves as well, and is not gone up to: a retreat.
enum class Round : uint8_t { Nobody, Monsters, Standing, Everyone };

// OutOfReach: the game would take the use from none of the cells that can be walked to (Walk::Spend).
enum class Progress { Going, Arrived, Blocked, NoRoute, Unreadable, NotTaken, OutOfReach };

// No way on foot to a thing further off than `reach`: the loaded floor does not
// get to it, and the remembered map shows it cut off. An object has its own cells in place of `reach` (Play::UsedFrom).
bool NoWay(const Lifecycle& state, const Scene& scene, const EntityModel::Entity& target, double reach,
	const std::optional<LevelRoute::Area>& border = std::nullopt);

// Where only teleport pads get to `target`: the first of the way, as a thing to walk to.
std::optional<EntityModel::Entity> FirstPad(const Lifecycle& state, const Scene& scene, const EntityModel::Entity& target);

class Walk {
public:
	// `by`: whose walk it is. `chase`: the thing walks off by itself, so coming no nearer to it for a while is no stall.
	void Start(WalkOrders::By by, bool chase = false) { walker_.Start(); by_ = by; chase_ = chase; goal_.reset(); told_.clear(); spent_.clear(); }
	bool Active() const { return walker_.Active(); }
	// The character cannot act, as last attended to: an order would be dropped.
	bool Busy() const { return busy_; }
	void Stop() noexcept;
	// One leg toward `target`, along the route found over known ground. `border`: the edge to reach, for a
	// border with no crossing known yet. `round`: who is walked round, if that is not much longer than up to them.
	// While the character is busy it goes on and does nothing, an arrival's use included.
	// An object is walked to the nearest cell that it is used from (Play::UsedFrom), one cell farther in where that is no way
	// round, and from the outermost cells it is arrived at only once the character no longer moves.
	Progress Advance(const Lifecycle& state, const Scene& scene, const EntityModel::Entity& target, double reach,
		const std::optional<LevelRoute::Area>& border, Round round, uint64_t now);
	// The game would not take the use of the object from where the character stands, `at`: another cell is walked to next.
	void Spend(CollisionWorld::Position at);
	// What the character is about, told at every update: a look alone could miss a short blow. The game drops
	// an order given in the middle of one, and the ground is not to be blamed for that. `casting`: a cast is under
	// way, which `body` hardly shows, and an order is lost to it just the same.
	void Attend(BodyState::Body body, bool casting, uint64_t now);
	// The unit the last look was walking to, if it went on: whether it moves is worth knowing in every update.
	struct Goal { uint8_t unit = EntityModel::Entity::NoUnit; uint32_t id = 0; };
	const std::optional<Goal>& Toward() const { return goal_; }
	// From when on a character that stands may be ordered again; 0 before the first (LookDue).
	uint64_t OrderFrom() const { return walker_.OrderFrom({}); }
	// After Blocked: plans again round the cells the game's refusal is blamed on (WalkObstacles::Refusals),
	// a few times (walk_retry.h); false when the walk is to be said blocked. `spares`: in a fight, where who stands in the
	// way will be gone in a moment, the ground under them is not blamed.
	bool Reroute(const Scene& scene, uint64_t now, bool spares = false);
	// Whether it did since this was last asked: the first step of the new way is for the next look to order.
	bool TakeRerouted() noexcept { return std::exchange(rerouted_, false); }
private:
	bool Led(const Lifecycle& state, const Scene& scene, const EntityModel::Entity& target, int margin,
		const std::optional<LevelRoute::Area>& border, uint64_t now, CollisionWorld::Position& ahead, size_t& wayCells);
	bool Takes(const ObjectReach::Cells& cells, CollisionWorld::Position at, ObjectReach::Spot least) const;
	RouteFinder::Route ToObject(const CollisionWorld::World& world, CollisionWorld::Position target, const ObjectReach::Cells& cells,
		RouteFinder::Settings settings) const;
	void LogRound(const RouteFinder::Route& route, const CollisionWorld::World& world, CollisionWorld::Position destination, RouteFinder::Settings settings,
		const std::vector<StandingUnits::Marker>& units, uint64_t now);
	void NoteStand(const CollisionWorld::World& world);
	AutoWalk::Walker walker_;
	Retries retries_;
	std::optional<Goal> goal_; // of the last look that ordered or went on
	WalkOrders::By by_ = WalkOrders::By::Nobody;
	bool chase_ = false;
	std::vector<CollisionWorld::Position> spent_; // cells of the object that the game would not take its use from
	bool busy_ = false, standing_ = false, moving_ = false; // the character, as last attended to; kept past Stop: it is not the walk's
	bool unnoted_ = false; // test mode: the character has not been seen to stand since the last order
	CollisionWorld::Position shortAt_{-1, -1}; // and where it last stood short of one
	bool ordered_ = false;
	bool rerouted_ = false;
	CollisionWorld::Position orderFrom_, lastOrder_; // where the character stood at the last order, for the log of a stall
	uint64_t ledLog_ = 0, ledPlaceAt_ = 0;
	bool ledGuess_ = false;
	CollisionWorld::Position ledPlace_{-1, -1};
	std::vector<StandingUnits::Marker> told_; // who the log was told of since the start
	uint64_t roundLog_ = 0;
};
}
