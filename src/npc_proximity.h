#pragma once

#include "entity_model.h"
#include "collision_world.h"
#include "speech_strings.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Friendly NPC announcer: while the player explores, the nearest talk-to NPC
// (never an enemy, object or item) is named once with its distance and screen
// direction as soon as it is inside range, so the left stick can track it
// without pushing the right stick. Pure logic over the same World and Entity
// list as the level scanner; unit-tested without the game.
namespace D2RAccess::NpcProximity {
// Off unless asked for: the jump to townsfolk says who is there when it is wanted (speech design, 10.8).
inline constexpr bool OnByDefault = false;
struct Settings {
	// Subtiles, same unit and default reach as the scanner's discovery (EntityModel::Settings).
	double range = EntityModel::Settings{}.range;
	// An announced NPC only counts as gone once it is this far beyond range,
	// so pacing on the boundary never repeats it.
	double releaseMargin = 3;
	// An NPC counts as seen only with a clear terrain line of sight: hearing a
	// name through a wall reads as "he is over there", and the player then walks
	// into the wall. Set false to announce NPCs the walls hide.
	bool requireLineOfSight = true;
	uint64_t intervalMs = 500; // poll period; announcements are diff-gated, not periodic
};
struct Announcement { EntityModel::Entity entity; double distance = 0; CollisionWorld::Position offset; };

class Tracker {
public:
	// One poll. Every friendly NPC inside range is remembered until it leaves
	// range plus the margin (or vanishes); the nearest remembered NPC is
	// announced the first time it is the nearest. Returns that announcement.
	std::optional<Announcement> Update(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities, const Settings& settings);
	void Reset();
private:
	std::map<uint32_t, bool> inRange_; // unit id -> already announced
};

// "Kashya, left, 12", said as a jump says it.
std::string Describe(const Announcement& announcement, const Strings::Table& strings);
}
