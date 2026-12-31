#pragma once

#include "entity_cues.h"
#include "entity_model.h"

#include <cstdint>
#include <optional>
#include <vector>

// The game's own target as a sound: a beep when the auto-target lands on an
// enemy in sight, the moment a sighted player sees it outlined. Pure; the
// rules are in docs/entity-cues.md.
namespace D2RAccess::Crosshair {
// The hover entry as NativeHover reads it, kept apart so the rule is testable.
struct Aim { uint32_t type = 0, id = 0; };
struct Settings {
	// Sound design: the pad's target hops between a pack's members several times
	// a second; a hop sooner than this after the last beep waits for the next poll.
	uint64_t gapMs = 250;
};
struct Lock {
	uint32_t id = 0;
	EntityCues::Bearing bearing;
};

class Tracker {
public:
	// A lock to sound when the target has become an enemy in sight not beeped for since it came on screen: within a
	// pack the target trades back and forth (live 2026-10-22: 340, 324, 340, 326, 340 in three seconds).
	std::optional<Lock> Update(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities,
		std::optional<Aim> aim, uint64_t nowMs, const Settings& settings = {});
	void Reset() { heard_.clear(); lastMs_.reset(); }
private:
	std::vector<uint32_t> heard_; // monsters beeped for that are still on screen
	std::optional<uint64_t> lastMs_;
};
}
