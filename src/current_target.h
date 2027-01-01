#pragma once

#include "combat_target.h"
#include "entity_model.h"
#include "collision_world.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The one thing the player has chosen. The scanner, the jump keys, the attack keys, a quick
// cast and the act key all set it and read it. Pure logic over what was just read of the world, unit-tested
// without the game; target_service.h holds the instance and speaks.
namespace D2RAccess::CurrentTarget {
using EntityModel::Entity;
using CollisionWorld::Position;

enum class Source { Scanner, Step, Pick, Fight, Use, Route, Pack };
const char* Name(Source source); // for the log
// Whether the player pointed at it, as against a key taking the nearest.
bool Deliberate(Source source);
enum class Loss { None, Dead, Missing };

// One look at the world. A list that could not be read is absent, which says nothing about the
// target; an empty one says nothing is there.
struct Reading {
	uint64_t now = 0;
	Position player{};
	const std::vector<Entity>* things = nullptr;
	std::optional<std::vector<Entity>> items;
	std::vector<uint32_t> dead; // monsters this look found dying or dead
	bool decisive = false;      // the player acts on it now: one look settles that it is gone
};

// A thing followed from look to look.
struct Tracked {
	Entity entity; // as last read; its place is the last known one
	Source source = Source::Scanner;
	uint64_t chosenMs = 0;
	uint64_t seenMs = 0;  // when it was last read; chosen counts as read
	bool placed = true; // false for a player whose whereabouts are not known
	Loss loss = Loss::None;
	int misses = 0; // looks in a row without it from where it would be seen, MissMs apart at least
	uint64_t missedMs = 0; // the last of those
	std::vector<uint32_t> beside; // its look-alikes, read along with it: none of them is it come back
	uint32_t namesake = 0; // an enemy of its name under an id not seen before, for the log
};

// Whether both are the same thing, as the scanner lists it and as a plain look reads it.
bool Same(const Entity& a, const Entity& b);
void Observe(Tracked& target, const Reading& reading);

class Holder {
public:
	// A change of level clears everything but a player; of game, everything. Level 0 is not known yet.
	void Enter(uint64_t session, int level);
	void Choose(const Entity& entity, Source source, uint64_t now);
	const Tracked* Get() const { return target_ ? &*target_ : nullptr; }
	bool Holds(const Entity& entity) const { return target_ && Same(target_->entity, entity); }
	void Clear() noexcept { target_.reset(); }
	void Observe(const Reading& reading) { if (target_) CurrentTarget::Observe(*target_, reading); }
	// A kill quest's boss is listed as a place; once its unit is loaded the target is that enemy.
	void Promote(const std::vector<Entity>& things);
private:
	std::optional<Tracked> target_;
	uint64_t session_ = 0;
	int level_ = 0;
};

// Which of `things` a step takes, `delta` on from the target. When the target is not among them:
// the first. `things` must not be empty.
size_t Step(const std::vector<const Entity*>& things, const Tracked* from, int delta);

// ---- what the act key does ----

// Nearest: no target, the nearest enemy is taken, else the nearest loot or chest. Nowhere: a player not to be found.
enum class Act { Nearest, Lost, Nowhere, Walk, Use, Strike };
Act ForUse(const Tracked* target);
// Whether the game may be told to use it: never an enemy, a living player or what has no unit.
bool Usable(const Entity& entity);
// Whether the act key goes for it with nothing chosen: loot and what holds it. The rest the player chooses, a way out above
// all: it would take them elsewhere (the owner, 2026-12-30).
bool TakenUnasked(const Entity& entity);
// Whether using it takes the player elsewhere: a portal, stairs, a passage; a waypoint only opens its menu.
bool Warps(const Entity& entity);
// Whether getting there is all there was to do with it: an area border, a room, a place on the map.
bool DoneOnArrival(const Entity& entity);
// A walk came to a teleport pad, or a retreat to the way out: whether that is now the target, for the
// next act to take. Not while it was only a leg of the way to the target (`goal`), nor over a choice
// made during the walk.
bool ArrivalTakesOver(const Tracked* target, const std::optional<Entity>& goal, uint64_t walkBeganMs);

// ---- which enemy an attack means ----

struct Aim {
	const CombatTarget::Candidate* at = nullptr; // the enemy to strike, of the list given
	bool chosen = false; // taken for being the nearest: to be named
	Loss loss = Loss::None; // the enemy meant is gone, and was `lost`
	Entity lost;
	std::optional<Entity> away; // the enemy meant is off the screen: kept, and said to be out of reach
	bool wait = false; // it was not in this look where it should be; the next ones tell
	bool stop = false; // the player has it that an attack ends with its target
};
// Shared by the held attack keys and a quick cast. `ranked` is what is on screen, nearest first.
class Attack {
public:
	// A key went down: the enemy chosen, else the nearest one. That becomes the target only in place of an enemy or
	// of none: a chest or a way out the player chose, and may be walking to, stays.
	Aim Press(Holder& holder, Reading reading, const std::vector<CombatTarget::Candidate>& ranked, bool nearestAfterKill);
	// The key is still down: follows the target from enemy to enemy, and stays on its own enemy
	// while the player looks at something else.
	Aim Hold(Holder& holder, const Reading& reading, const std::vector<CombatTarget::Candidate>& ranked, bool nearestAfterKill);
	void Clear() noexcept { foe_.reset(); }
private:
	void Nearest(Aim& aim, Holder& holder, const std::vector<CombatTarget::Candidate>& ranked, uint64_t now);
	std::optional<Tracked> foe_;
};
}
