#pragma once

#include "entity_model.h"

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Which things on the ground the player put there: what they carried and is now lying there, and a pile of as much gold as
// their purse lost. F doesn't take those by itself; the player can still choose them. Pure. docs/current-target.md
namespace D2RAccess::OwnDrops {
class Memory {
public:
	void Carries(uint32_t id);
	// The gold they carry, below 0 when unreadable.
	void Purse(int gold);
	// What lies on the ground in the loaded rooms.
	void Sees(const std::vector<EntityModel::Entity>& ground);
	bool Own(const EntityModel::Entity& thing) const { return Had(thing.id); }
	bool Had(uint32_t id) const { return carried_.contains(id); }
	void Reset() { *this = {}; }
private:
	std::unordered_set<uint32_t> carried_;                         // ever, in this game
	std::unordered_map<uint32_t, EntityModel::Entity> lying_;      // of those, on the ground when last seen
	std::unordered_set<uint32_t> piles_;                           // of gold, older than the last look
	std::unordered_set<uint32_t> fresh_;                           // of gold, first seen by the last look
	int purse_ = -1, spent_ = 0;                                   // what the purse lost, until a pile accounts for it or it changes again
};
}
