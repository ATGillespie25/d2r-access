#include "jump.h"

#include "death_place.h"
#include "native_level_exits.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace D2RAccess::Jump {
using EntityRadar::Category;

bool Offers(Kind kind, const Entity& entity) {
	using Thing = EntityRadar::Kind;
	// The way back to where the player died is listed as a corpse, whatever leads there.
	const bool corpse = entity.kind == Thing::Corpse || entity.category == Category::Corpse;
	switch (kind) {
	case Kind::Enemy:      return entity.kind == Thing::Enemy;
	case Kind::Unexplored: return entity.category == Category::UnexploredRoom;
	case Kind::Loot:       return entity.kind == Thing::Item;
	case Kind::Object:     return corpse || (entity.kind == Thing::Object && !entity.doorway);
	case Kind::Exit:       return entity.kind == Thing::Exit && !corpse && entity.category != Category::UnexploredRoom;
	case Kind::Player:     return entity.kind == Thing::Player;
	case Kind::Townsfolk:  return entity.kind == Thing::Npc;
	}
	return false;
}

void ListOpened(std::vector<Entity>& things, const std::vector<QuestSeals::Opened>& seals, const Strings::Table& strings) {
	for (const auto& seal : seals) {
		Entity entity;
		entity.kind = EntityRadar::Kind::Object;
		entity.category = Category::Interactable;
		entity.position = seal.position;
		entity.placeId = NativeLevelExits::Identity(seal.position);
		entity.id = static_cast<uint32_t>(entity.placeId);
		entity.seal = seal.ordinal;
		entity.mapLandmark = true; // nothing to read again, and nothing to use
		char name[256]{};
		std::snprintf(name, sizeof name, strings.sealOpened, seal.name.c_str());
		entity.name = name;
		std::erase_if(things, [&](const Entity& thing) { return thing.seal == seal.ordinal || CurrentTarget::Same(thing, entity); });
		things.push_back(std::move(entity));
	}
}

void OwnDeathFirst(std::vector<MapSurvey::Landmark>& listed) {
	// Only the place itself: the way to it is an exit or a waypoint, not a corpse.
	std::vector<CollisionWorld::Position> own;
	for (const auto& place : listed) if (place.entity.ownCorpse) own.push_back(place.entity.position);
	std::erase_if(listed, [&](const auto& place) {
		return place.entity.placeId == DeathPlace::Identity && place.entity.kind == EntityRadar::Kind::Corpse
			&& std::ranges::any_of(own, [&](const CollisionWorld::Position& at) {
				return std::hypot(at.x - place.entity.position.x, at.y - place.entity.position.y) <= DeathPlace::SameSpot; });
	});
	const auto rest = std::stable_partition(listed.begin(), listed.end(), [](const auto& place) { return place.entity.ownCorpse; });
	// The place has an identity, and the way to it is an exit or a waypoint listed as a corpse. Another player's corpse is neither.
	std::stable_partition(rest, listed.end(), [](const auto& place) {
		return place.entity.category == Category::Corpse && (place.entity.placeId || place.entity.kind != EntityRadar::Kind::Corpse); });
}

Pass::Heard Pass::Hear(const std::vector<const Entity*>& things, size_t index) {
	Heard heard{*things[index], {}};
	for (const auto* other : things)
		if (other->id != heard.entity.id && EntityRadar::Recreated(heard.entity, *other)) heard.beside.push_back(other->id);
	return heard;
}

std::optional<size_t> Pass::Find(const Heard& heard, const std::vector<const Entity*>& things) {
	for (size_t i = 0; i < things.size(); ++i)
		if (CurrentTarget::Same(heard.entity, *things[i])) return i;
	// An enemy of the same name is another enemy.
	if (heard.entity.kind == EntityRadar::Kind::Enemy) return std::nullopt;
	for (size_t i = 0; i < things.size(); ++i)
		if (EntityRadar::Recreated(heard.entity, *things[i])
			&& std::find(heard.beside.begin(), heard.beside.end(), things[i]->id) == heard.beside.end()) return i;
	return std::nullopt;
}

std::optional<Pick> Pass::Step(Kind kind, uint64_t session, int level, const std::vector<const Entity*>& things,
	const CurrentTarget::Tracked* held, int delta, uint64_t now) {
	if (kind != kind_ || session != session_ || level != level_ || now - pressedMs_ >= PassMs) heard_.clear();
	kind_ = kind;
	session_ = session;
	level_ = level;
	pressedMs_ = now;
	if (things.empty()) { heard_.clear(); return std::nullopt; }

	if (held && held->loss == CurrentTarget::Loss::None && now - held->chosenMs < PassMs)
		if (const auto listed = Find({held->entity, held->beside}, things)) {
			const auto known = std::find_if(heard_.begin(), heard_.end(), [&](const Heard& heard) { return Find(heard, things) == listed; });
			at_ = static_cast<size_t>(known - heard_.begin());
			if (known == heard_.end()) heard_.push_back(Hear(things, *listed));
		}

	const auto say = [&](size_t at, size_t index, Edge edge) {
		at_ = at;
		heard_[at] = Hear(things, index);
		return Pick{index, edge};
	};
	const auto begin = [&](size_t index, Edge edge) {
		heard_ = {Hear(things, index)};
		at_ = 0;
		return Pick{index, edge};
	};
	if (heard_.empty()) return begin(0, Edge::None);

	std::vector<std::optional<size_t>> present;
	for (const auto& heard : heard_) present.push_back(Find(heard, things));
	if (delta > 0) {
		for (size_t i = at_ + 1; i < present.size(); ++i)
			if (present[i]) return say(i, *present[i], Edge::None);
		for (size_t i = 0; i < things.size(); ++i) {
			if (std::find(present.begin(), present.end(), i) != present.end()) continue;
			heard_.emplace_back();
			return say(heard_.size() - 1, i, Edge::None);
		}
		return begin(0, Edge::Start);
	}
	for (size_t i = at_; i-- > 0;)
		if (present[i]) return say(i, *present[i], Edge::None);
	if (things.size() == 1) return begin(0, Edge::Start);
	// Back past the first: as if all of them had been heard, and this were the last.
	heard_.clear();
	for (size_t i = 0; i < things.size(); ++i) heard_.push_back(Hear(things, i));
	return say(things.size() - 1, things.size() - 1, Edge::End);
}

std::vector<MapSurvey::Landmark> InOrderToExplore(std::vector<MapSurvey::Landmark> listed, const std::optional<std::vector<uint64_t>>& roomsAway,
	const std::vector<uint64_t>& pastPads, const std::vector<uint64_t>& leaveOut) {
	const auto position = [](const std::vector<uint64_t>& ids, uint64_t id) {
		return static_cast<size_t>(std::find(ids.begin(), ids.end(), id) - ids.begin());
	};
	std::vector<std::pair<size_t, MapSurvey::Landmark>> ranked;
	for (auto& place : listed) {
		const uint64_t id = place.entity.placeId;
		if (!Offers(Kind::Unexplored, place.entity) || position(leaveOut, id) < leaveOut.size()) continue;
		const size_t walked = roomsAway ? roomsAway->size() : 0;
		size_t rank = roomsAway ? position(*roomsAway, id) : 0;
		if (place.entity.kind != EntityRadar::Kind::Room) rank = walked + 1;
		else if (position(pastPads, id) < pastPads.size()) rank = walked;
		else if (roomsAway && rank == walked) continue;
		ranked.emplace_back(rank, std::move(place));
	}
	std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	std::vector<MapSurvey::Landmark> result;
	for (auto& entry : ranked) result.push_back(std::move(entry.second));
	return result;
}
}
