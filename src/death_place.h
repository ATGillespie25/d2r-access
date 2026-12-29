#pragma once

#include "entity_model.h"
#include "collision_world.h"
#include "speech_strings.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Where the player's corpses lie, by the deaths that left them, and the way back to it over the ways
// out already found. Pure logic: the service records and lists it.
// `docs/death-place.md`
namespace D2RAccess::DeathPlace {

// The death place's identity in the scanner; no position identity reaches it.
inline constexpr uint64_t Identity = UINT64_MAX;
// Policy, in subtiles: a corpse this near the place of death is what lies there, and is listed once.
inline constexpr double SameSpot = 5;

struct Record {
	uint32_t seed = 0; // NativeDrlg::MapSeed: one map, whatever its level
	int level = 0;
	CollisionWorld::Position position;
	bool operator==(const Record& other) const {
		return seed == other.seed && level == other.level && position.x == other.position.x && position.y == other.position.y;
	}
};

// The places of this game where a corpse of the player's still lies. A corpse says
// where it is only when loaded, but the roster lists its id from anywhere, so each
// place is tied to the id that appeared with the death, and goes when that id does.
class Memory {
public:
	// The corpse is made as the death animation ends, before the death screen or just after it.
	static constexpr uint64_t ClaimMs = 5000;
	// Another game: every corpse was moved to town, so none lies where the player fell.
	void Enter(uint64_t session);
	// `at` is the time of the death screen.
	void Died(const Record& record, uint64_t at);
	// The ids of the player's corpses, read now. The number of places forgotten.
	size_t Observe(const std::vector<uint32_t>& corpses, uint64_t now);
	// The latest on this map, once its corpse is known.
	const Record* Find(uint32_t seed) const;
private:
	struct Place { Record record; uint32_t corpse = 0; };
	struct Death { Record record; uint64_t at = 0, readable = 0; };
	void Claim();
	uint64_t m_session = 0;
	bool m_read = false;                   // m_listed is a real reading, not the empty start
	std::vector<uint32_t> m_listed;        // at the last reading
	std::map<uint32_t, uint64_t> m_fresh;  // corpses no death has claimed yet, by when they appeared
	std::optional<Death> m_death;          // waiting for its corpse
	std::vector<Place> m_places;           // latest first
};

// Each level's known ways out: exits with their destination level, and waypoints.
using KnownPlaces = std::map<int, std::vector<EntityModel::Entity>>;

struct Step {
	EntityModel::Entity landmark; // on the current level: an exit, or its waypoint
	int next = 0;                 // the level it leads to; for a waypoint, the one to pick
	bool waypoint = false;
};

// The first step from `current` toward `target`: the exit starting the fewest
// level changes over known exits, the nearest to `player` among equals. With
// no such route, the current level's waypoint to the known waypoint nearest to
// `target` by exits. Nothing when neither is known.
std::optional<Step> NextStep(int current, int target, const KnownPlaces& known, CollisionWorld::Position player);

// What the step is called. `target` is the level died on and `died` its name; `next` is the name of the level to pick
// at a waypoint. A step straight into that level names it once: the exit's own name would only repeat it.
std::string StepName(const Step& step, int target, const std::string& died, const std::string& next, const Strings::Table& strings);

// The death place as a scanner landmark in the corpse category.
EntityModel::Entity Landmark(const Record& record, std::string name);

}
