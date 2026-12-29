#include "drops.h"

#include "entity_radar.h"
#include "ground_item_text.h"
#include "spoken_direction.h"

#include <D2RLPlugin/item.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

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

std::vector<Item> Watch::Update(const GroundItems::Snapshot& snapshot, Level level, uint64_t now, uint32_t held) {
	Hold(held);
	if (!started_) { started_ = true; arrived_ = now; }
	else if (Distance(player_, snapshot.player) > Jumped) {
		// Everything around the new place comes into reach at once.
		for (const auto& item : snapshot.items) known_.insert(item.id);
	}
	player_ = snapshot.player;
	const bool settling = now - arrived_ < ArrivalMs;
	for (const auto& item : snapshot.items) {
		if (!known_.insert(item.id).second || settling) continue;
		if (Distance(item.position, snapshot.player) > OnScreen || !Rank(item, level)) continue;
		if (landed_.empty()) firstLanded_ = now;
		landed_.push_back(item.id);
		lastLanded_ = now;
	}
	if (landed_.empty() || (now - lastLanded_ < SettleMs && now - firstLanded_ < MergeMs)) return {};
	std::vector<Item> drops;
	// One already taken by somebody is no use to say.
	for (const auto& item : snapshot.items)
		if (Rank(item, level) && std::find(landed_.begin(), landed_.end(), item.id) != landed_.end()) drops.push_back(item);
	landed_.clear();
	std::stable_sort(drops.begin(), drops.end(), [level](const Item& a, const Item& b) { return Rank(a, level) > Rank(b, level); });
	return drops;
}

std::string Say(const std::vector<Item>& drops, GroundItems::Point player, const Strings::Table& strings) {
	if (drops.empty()) return {};
	const auto& best = drops.front();
	const bool equipment = best.sound != Sound::Quest && best.sound != Sound::Rune;
	std::string text = equipment ? GroundItemText::WithQuality(best.baseName, best.quality, strings) : best.baseName;
	const CollisionWorld::Position offset{best.position.x - player.x, best.position.y - player.y};
	if (!text.empty()) text += strings.listSeparator;
	text += EntityRadar::UnderPlayer(std::hypot(offset.x, offset.y), {}) ? strings.scanAdjacent : SpokenDirection::Of(offset, strings);
	if (drops.size() > 1) {
		char more[80]{};
		std::snprintf(more, sizeof more, strings.dropsMore, static_cast<int>(drops.size() - 1));
		text += ". ";
		text += more;
	}
	return text;
}
}
