#include "own_drops.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::OwnDrops {
void Memory::Carries(uint32_t id) {
	if (!id) return;
	carried_.insert(id);
	lying_.erase(id);
}

void Memory::Purse(int gold) {
	if (gold < 0) return;
	if (purse_ >= 0 && gold != purse_) spent_ = std::max(purse_ - gold, 0);
	purse_ = gold;
}

void Memory::Sees(const std::vector<EntityModel::Entity>& ground) {
	// The pile and the purse may change a look apart, so a pile counts as new for two.
	auto before = std::exchange(fresh_, {});
	for (const auto& thing : ground) {
		if (!carried_.contains(thing.id)) {
			// A room loaded again gives what lies there new ids.
			const auto known = std::ranges::find_if(lying_, [&](const auto& lay) {
				return EntityModel::Recreated(lay.second, thing) && std::ranges::find(ground, lay.first, &EntityModel::Entity::id) == ground.end();
			});
			const bool pile = thing.gold && !piles_.contains(thing.id);
			if (known != lying_.end()) lying_.erase(known);
			else if (pile && spent_ > 0 && *thing.gold == spent_) spent_ = 0;
			else {
				if (pile && !before.contains(thing.id)) fresh_.insert(thing.id);
				continue;
			}
			carried_.insert(thing.id);
		}
		lying_.insert_or_assign(thing.id, thing);
	}
	piles_.merge(before);
}
}
