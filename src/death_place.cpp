#include "death_place.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <deque>

namespace D2RAccess::DeathPlace {

namespace {

using EntityRadar::Category;
using EntityRadar::Entity;
using EntityRadar::Kind;

bool IsExit(const Entity& entity) {
	return entity.kind == Kind::Exit && entity.category == Category::Exit && entity.destinationLevel != 0;
}
bool IsWaypoint(const Entity& entity) { return entity.category == Category::Waypoint; }

double Distance(CollisionWorld::Position a, CollisionWorld::Position b) { return std::hypot(b.x - a.x, b.y - a.y); }

// Level changes from each known level to `target` over known exits.
std::map<int, int> HopsTo(int target, const KnownPlaces& known) {
	std::map<int, int> hops{{target, 0}};
	std::deque<int> queue{target};
	while (!queue.empty()) {
		const int level = queue.front();
		queue.pop_front();
		for (const auto& [from, places] : known) {
			if (hops.contains(from)) continue;
			if (std::any_of(places.begin(), places.end(), [level](const Entity& place) {
					return IsExit(place) && static_cast<int>(place.destinationLevel) == level;
				})) {
				hops[from] = hops[level] + 1;
				queue.push_back(from);
			}
		}
	}
	return hops;
}

// The nearest of the current level's places `match` selects, ranked first by `rank` (lower is better).
template<class Match, class Rank> const Entity* Best(const std::vector<Entity>& places, CollisionWorld::Position player, Match match, Rank rank) {
	const Entity* best = nullptr;
	int bestRank = INT_MAX;
	double bestDistance = 0;
	for (const Entity& place : places) {
		if (!match(place)) continue;
		const int placeRank = rank(place);
		const double distance = Distance(player, place.position);
		if (placeRank < bestRank || (placeRank == bestRank && distance < bestDistance)) {
			best = &place;
			bestRank = placeRank;
			bestDistance = distance;
		}
	}
	return best;
}

}

void Memory::Enter(uint64_t session) {
	if (session == m_session) return;
	*this = {};
	m_session = session;
}

void Memory::Died(const Record& record, uint64_t at) {
	m_death = Death{record, at, 0};
	Claim();
}

void Memory::Claim() {
	if (!m_death) return;
	for (const auto& [corpse, seen] : m_fresh)
		if (seen + ClaimMs >= m_death->at) {
			m_places.insert(m_places.begin(), Place{m_death->record, corpse});
			m_fresh.erase(corpse);
			m_death.reset();
			return;
		}
}

size_t Memory::Observe(const std::vector<uint32_t>& corpses, uint64_t now) {
	const auto listed = [&corpses](uint32_t id) { return std::find(corpses.begin(), corpses.end(), id) != corpses.end(); };
	if (m_read)
		for (const uint32_t id : corpses)
			if (std::find(m_listed.begin(), m_listed.end(), id) == m_listed.end()) m_fresh.emplace(id, now);
	m_listed = corpses;
	m_read = true;
	std::erase_if(m_fresh, [&](const auto& fresh) { return !listed(fresh.first); });
	Claim();
	if (m_death) {
		// A death with nothing worn leaves no corpse, and so no place to go back to.
		if (!m_death->readable) m_death->readable = now;
		else if (now >= m_death->readable + ClaimMs) m_death.reset();
	}
	return std::erase_if(m_places, [&](const Place& place) { return !listed(place.corpse); });
}

const Record* Memory::Find(uint32_t seed) const {
	const auto found = std::find_if(m_places.begin(), m_places.end(), [seed](const Place& place) { return place.record.seed == seed; });
	return found == m_places.end() ? nullptr : &found->record;
}

std::optional<Step> NextStep(int current, int target, const KnownPlaces& known, CollisionWorld::Position player) {
	const auto here = known.find(current);
	if (current == target || here == known.end()) return std::nullopt;
	const auto hops = HopsTo(target, known);
	const auto hopsOf = [&hops](int level) {
		const auto found = hops.find(level);
		return found == hops.end() ? INT_MAX : found->second;
	};
	const Entity* exit = Best(here->second, player,
		[&](const Entity& place) { return IsExit(place) && hopsOf(static_cast<int>(place.destinationLevel)) != INT_MAX; },
		[&](const Entity& place) { return hopsOf(static_cast<int>(place.destinationLevel)); });
	if (exit) return Step{*exit, static_cast<int>(exit->destinationLevel), false};
	const Entity* waypoint = Best(here->second, player, IsWaypoint, [](const Entity&) { return 0; });
	if (!waypoint) return std::nullopt;
	int next = 0, nextHops = INT_MAX;
	for (const auto& [level, places] : known) {
		if (level == current || hopsOf(level) >= nextHops || std::none_of(places.begin(), places.end(), IsWaypoint)) continue;
		next = level;
		nextHops = hopsOf(level);
	}
	if (!next) return std::nullopt;
	return Step{*waypoint, next, true};
}

std::string StepName(const Step& step, int target, const std::string& died, const std::string& next, const Strings::Table& strings) {
	const char* const place = step.landmark.name.c_str();
	const bool into = step.next == target;
	char name[512]{};
	if (step.waypoint && into) std::snprintf(name, sizeof name, strings.deathRouteWaypointInto, place, died.c_str());
	else if (step.waypoint) std::snprintf(name, sizeof name, strings.deathRouteWaypoint, died.c_str(), place, next.c_str());
	else if (into) std::snprintf(name, sizeof name, strings.deathRouteInto, died.c_str());
	else std::snprintf(name, sizeof name, strings.deathRoute, died.c_str(), place);
	return name;
}

EntityRadar::Entity Landmark(const Record& record, std::string name) {
	return {static_cast<uint32_t>(Identity), Kind::Corpse, record.position, std::move(name), Identity, false, Category::Corpse};
}

}
