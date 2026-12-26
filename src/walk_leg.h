#pragma once

#include "auto_walk.h"
#include "entity_radar.h"
#include "level_route.h"
#include "play_lifecycle.h"
#include "play_scene.h"
#include "radar.h"
#include "steer_hold.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>

// Walking to a thing however far it is on the level, a leg at a time: over the loaded floor, and past
// it over what the game has shown of the level. Shared by the walks (movement_service.h) and by the key
// that walks while held (steer_service.h). It decides nothing about speech. UI thread only.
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
	// `chase`: the thing walks off by itself, so coming no nearer to it for a while is no stall.
	void Start(bool chase = false) { walker_.Start(); chase_ = chase; }
	bool Active() const { return walker_.Active(); }
	void Stop() noexcept;
	// One leg toward `target`, along the route the beacon would ping. `border`: the edge to reach, for a
	// border with no crossing known yet. `layer`: whether what stands on the floor is walked round.
	// While the character is busy it goes on and does nothing, an arrival's use included.
	Progress Advance(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target, double reach,
		const std::optional<LevelRoute::Area>& border, Radar::Layer layer, uint64_t now);
	// What the character is about, told at every update: a look alone could miss a short blow. The game drops
	// an order given in the middle of one, and the ground is not to be blamed for that.
	void Attend(SteerHold::Body body, uint64_t now);
	// After Blocked: plans again round the cells the game's refusal is blamed on (WalkObstacles::Refusals),
	// a few times; false when the walk is to be said blocked.
	bool Reroute(const Scene& scene, uint64_t now);
private:
	bool Led(const Lifecycle& state, const Scene& scene, const EntityRadar::Entity& target, int margin,
		const std::optional<LevelRoute::Area>& border, uint64_t now, Radar::Position& ahead, size_t& wayCells);
	AutoWalk::Walker walker_;
	int reroutes_ = 0;
	bool chase_ = false;
	SteerHold::Body body_ = SteerHold::Body::Unknown; // kept past Stop: it is the character's, not the walk's
	bool ordered_ = false;
	Radar::Position orderFrom_, lastOrder_; // where the character stood at the last order, for the log of a stall
	uint64_t ledLog_ = 0, ledPlaceAt_ = 0;
	bool ledGuess_ = false;
	Radar::Position ledPlace_{-1, -1};
};
}
