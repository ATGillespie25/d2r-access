#include "death_place_service.h"

#include "async_log.h"
#include "death_place.h"
#include "native_entities.h"
#include "speech_strings.h"
#include "terrain_service.h"

#include <atomic>
#include <cstdio>
#include <windows.h>

namespace D2RAccess::DeathPlaceService {

namespace {

const D2RL::PluginContext* g_context = nullptr;
DeathPlace::Memory g_memory;
std::atomic<uint64_t> g_diedAt{0}; // when the death screen opened, 0 with no death pending
DeathPlace::Record g_alive;        // the last place the player was read standing

}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void NoteDeath() { g_diedAt = GetTickCount64(); }

void Unregister() {
	g_context = nullptr;
	g_memory = {}; g_alive = {}; g_diedAt = 0;
}

void Track(uint64_t session, uint32_t seed, int level, Radar::Position player, const std::vector<uint32_t>* corpses) {
	g_memory.Enter(session);
	if (const uint64_t at = g_diedAt.exchange(0); at && g_alive.seed) {
		g_memory.Died(g_alive, at);
		AsyncLog::InfoF(g_context, "[death] recorded level=%d at=%.0f,%.0f", g_alive.level, g_alive.position.x, g_alive.position.y);
	}
	if (corpses)
		if (const size_t gone = g_memory.Observe(*corpses, GetTickCount64()))
			AsyncLog::InfoF(g_context, "[death] %zu forgotten: its corpse is taken", gone);
	if (seed) g_alive = {seed, level, player};
}

std::vector<EntityRadar::Entity> Landmarks(uint32_t seed, int level, Radar::Position player,
	const std::vector<EntityRadar::Entity>& here) {
	const auto* death = seed ? g_memory.Find(seed) : nullptr;
	if (!death) return {};
	const Strings::Table& strings = Strings::Current();
	if (death->level == level) return {DeathPlace::Landmark(*death, strings.deathPlace)};
	auto known = TerrainService::MapPlaces(seed);
	known[level] = here;
	const auto step = DeathPlace::NextStep(level, death->level, known, player);
	if (!step) return {};
	auto entity = step->landmark;
	const auto died = NativeEntities::LevelName(static_cast<uint32_t>(death->level));
	char name[512]{};
	if (step->waypoint)
		std::snprintf(name, sizeof name, strings.deathRouteWaypoint, died.c_str(), entity.name.c_str(),
			NativeEntities::LevelName(static_cast<uint32_t>(step->next)).c_str());
	else std::snprintf(name, sizeof name, strings.deathRoute, died.c_str(), entity.name.c_str());
	entity.name = name;
	entity.nameKey.clear(); // composed, not a game string
	entity.category = EntityRadar::Category::Corpse;
	return {entity};
}

}
