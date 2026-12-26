#include "level_view.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::LevelRoute {
void Mask(Radar::World& world, const std::vector<NativeRooms::Room>& rooms) {
	for (const auto& room : rooms) {
		const auto bounds = NativeRooms::Subtiles(room);
		for (auto& grid : world.rooms) {
			const int minX = std::max(bounds.minX, grid.x), maxX = std::min(bounds.maxX, grid.x + grid.width);
			const int minY = std::max(bounds.minY, grid.y), maxY = std::min(bounds.maxY, grid.y + grid.height);
			for (int y = minY; y < maxY; ++y)
				for (int x = minX; x < maxX; ++x) {
					const size_t index = static_cast<size_t>(y - grid.y) * grid.width + static_cast<size_t>(x - grid.x);
					if (index < grid.cells.size()) grid.cells[index] |= Radar::Collision::Blank;
				}
		}
	}
}

void View::Limit(const Memory& raw, Radar::World& world, const Limits& limits, uint64_t now) {
	Key key{raw.Session(), raw.Level(), limits.as, {}};
	key.unknown.reserve(limits.unknown.size());
	for (const auto& room : limits.unknown) key.unknown.push_back(room.id);
	std::sort(key.unknown.begin(), key.unknown.end());
	const bool learnt = raw.Revision() != raw_;
	if (!held_ || !(key == key_) || (learnt && (limits.begins || stale_ || now - taken_ >= ViewRefreshMs))) {
		copy_ = raw.Veiled(limits.unknown, limits.as, ++id_);
		key_ = std::move(key);
		raw_ = raw.Revision();
		taken_ = now;
		held_ = true;
		stale_ = false;
	}
	Mask(world, limits.unknown);
	world.view = id_;
}

const Memory* View::Of(const Radar::World& world) const {
	return held_ && world.view == id_ && world.session == key_.session && world.level == key_.level ? &copy_ : nullptr;
}

void View::Clear() {
	key_ = {};
	copy_ = {};
	raw_ = taken_ = 0;
	held_ = stale_ = false;
}
}
