#include "drops.h"

#include "entity_model.h"
#include "ground_item_text.h"
#include "spoken_direction.h"

#include <D2RLPlugin/item.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::Drops {
namespace {
using GroundItems::Item;
using GroundItems::Sound;
double Distance(GroundItems::Point a, GroundItems::Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
}

int Rank(const Item& item, Level level) {
	using Q = D2RL::Items::Quality;
	enum { Unsaid, Magic, Rare, Rune, Set, Unique, Quest };
	if (level >= Level::Off) return Unsaid;
	switch (item.sound) {
	case Sound::Quest: return Quest;
	case Sound::Rune: return Rune;
	case Sound::Legendary: return item.quality == static_cast<uint32_t>(Q::Unique) ? Unique : Set;
	case Sound::Rare: return level <= Level::RareUp ? Rare : Unsaid;
	case Sound::Magic: return level == Level::MagicUp ? Magic : Unsaid;
	default: return Unsaid;
	}
}

std::vector<Item> Watch::Update(const GroundItems::Snapshot& snapshot, Level level, uint32_t held) {
	Hold(held);
	const bool missed = std::exchange(missed_, false);
	// On arrival, and after a jump, everything around the place comes into reach at once.
	if (!std::exchange(started_, true) || Distance(player_, snapshot.player) > Jumped)
		for (const auto& item : snapshot.items) if (!falling_.contains(item.id)) known_.insert(item.id);
	const auto before = std::exchange(player_, snapshot.player);
	unseen_.clear();
	const auto fell = std::exchange(falling_, {});
	for (const auto& item : snapshot.falling) if (Rank(item, level) && !known_.contains(item.id)) falling_.insert(item.id);
	for (const auto& item : snapshot.items) {
		if (!known_.insert(item.id).second || Distance(item.position, snapshot.player) > OnScreen || !Rank(item, level)) continue;
		if (!missed && !fell.contains(item.id)) {
			if (Distance(item.position, before) <= OnScreen) unseen_.push_back(item.id);
			continue;
		}
		if (landed_.empty()) pile_.assign(falling_.begin(), falling_.end());
		landed_.push_back(item.id);
	}
	std::erase_if(pile_, [this](uint32_t id) { return !falling_.contains(id); });
	if (landed_.empty() || !pile_.empty()) return {};
	std::vector<Item> drops;
	// One already taken by somebody is no use to say.
	for (const auto& item : snapshot.items)
		if (Rank(item, level) && std::find(landed_.begin(), landed_.end(), item.id) != landed_.end()) drops.push_back(item);
	landed_.clear();
	std::stable_sort(drops.begin(), drops.end(), [level](const Item& a, const Item& b) { return Rank(a, level) > Rank(b, level); });
	return drops;
}

std::string Say(const Item& drop, GroundItems::Point player, const Strings::Table& strings) {
	if (Distance(drop.position, player) > OnScreen) return {};
	const bool equipment = drop.sound != Sound::Quest && drop.sound != Sound::Rune;
	std::string text = equipment ? GroundItemText::WithQuality(drop.baseName, drop.quality, strings) : drop.baseName;
	const CollisionWorld::Position offset{drop.position.x - player.x, drop.position.y - player.y};
	if (!text.empty()) text += strings.listSeparator;
	text += EntityModel::UnderPlayer(std::hypot(offset.x, offset.y), {}) ? strings.scanAdjacent : SpokenDirection::Of(offset, strings);
	return text;
}
}
