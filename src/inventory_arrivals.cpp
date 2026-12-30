#include "inventory_arrivals.h"

#include <algorithm>

namespace D2RAccess::InventoryArrivals {
namespace {
const Item* Find(const std::vector<Item>& items, uint32_t id) {
	const auto found = std::find_if(items.begin(), items.end(), [&](const Item& known) { return known.id == id; });
	return found == items.end() ? nullptr : &*found;
}
}

bool InStash(Place place) { return place == Place::PersonalStash || place == Place::SharedStash; }

std::vector<Arrival> Diff(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldBefore) {
	std::vector<Arrival> result;
	for (const auto& item : now) {
		if ((item.place != Place::Backpack && item.place != Place::Belt) || item.id == heldBefore) continue;
		const auto* previous = Find(before, item.id);
		if (!previous || InStash(previous->place)) result.push_back({item, false});
		else if (previous->place == Place::Worn) result.push_back({item, true});
	}
	return result;
}

std::vector<Item> Departures(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldNow) {
	std::vector<Item> result;
	for (const auto& item : before) {
		if ((item.place != Place::Backpack && item.place != Place::Cube && !InStash(item.place)) || item.id == heldNow) continue;
		if (!Find(now, item.id)) result.push_back(item);
	}
	return result;
}

std::vector<Item> Stashed(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldBefore) {
	std::vector<Item> result;
	for (const auto& item : now) {
		if (!InStash(item.place) || item.id == heldBefore) continue;
		if (const auto* previous = Find(before, item.id); previous && (previous->place == Place::Backpack || previous->place == Place::Worn))
			result.push_back(item);
	}
	return result;
}

std::vector<Item> Equipped(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldBefore) {
	std::vector<Item> result;
	for (const auto& item : now) {
		if (item.place != Place::Worn || item.id == heldBefore) continue;
		const auto* previous = Find(before, item.id);
		if (previous && (previous->place == Place::Backpack || previous->place == Place::Cube || InStash(previous->place)))
			result.push_back(item);
	}
	return result;
}

bool NoRoom(const std::vector<Item>& items, const Item& wanted, SizeOf sizeOf) {
	constexpr int Columns = 10, Rows = 4;
	const Size size = sizeOf(wanted.code);
	if (size.width < 1 || size.height < 1) return false;
	bool taken[Rows][Columns]{};
	for (const auto& item : items) {
		if (item.place != Place::Backpack) continue;
		const Size other = sizeOf(item.code);
		if (other.width < 1 || other.height < 1) return false;
		for (int y = std::max(0, item.y); y < std::min(Rows, item.y + other.height); ++y)
			for (int x = std::max(0, item.x); x < std::min(Columns, item.x + other.width); ++x) taken[y][x] = true;
	}
	for (int top = 0; top + size.height <= Rows; ++top)
		for (int left = 0; left + size.width <= Columns; ++left) {
			bool free = true;
			for (int y = top; free && y < top + size.height; ++y)
				for (int x = left; free && x < left + size.width; ++x) free = !taken[y][x];
			if (free) return false;
		}
	return true;
}

std::vector<Move> Moves(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldBefore) {
	const auto carried = [](Place place) { return place == Place::Backpack || place == Place::Cube || InStash(place); };
	std::vector<Move> result;
	for (const auto& item : now) {
		if (!carried(item.place) || item.id == heldBefore) continue;
		if (const auto* previous = Find(before, item.id); previous && carried(previous->place) && previous->place != item.place)
			result.push_back({item, previous->place});
	}
	return result;
}

std::vector<Item> NewInCube(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldBefore) {
	std::vector<Item> result;
	for (const auto& item : now)
		if (item.place == Place::Cube && item.id != heldBefore && !Find(before, item.id)) result.push_back(item);
	return result;
}

int CubeConsumed(const std::vector<Item>& before, const std::vector<Item>& now, uint32_t heldNow) {
	int gone = 0;
	for (const auto& item : before)
		if (item.place == Place::Cube && item.id != heldNow && !Find(now, item.id)) ++gone;
	return gone;
}

std::vector<Group> Grouped(const std::vector<Item>& items) {
	std::vector<Group> result;
	for (const auto& item : items) {
		const auto same = std::find_if(result.begin(), result.end(),
			[&](const Group& group) { return group.item.classId == item.classId && group.item.quality == item.quality; });
		if (same == result.end()) result.push_back({item, 1});
		else ++same->count;
	}
	return result;
}

}
