#include "death_place_service.h"

#include "async_log.h"
#include "body_state.h"
#include "death_place.h"
#include "native_entities.h"
#include "speech_strings.h"
#include "terrain_service.h"

#include <atomic>

namespace D2RAccess::DeathPlaceService {

namespace {

const D2RL::PluginContext* g_context = nullptr;
DeathPlace::Memory g_memory;
std::atomic<bool> g_died{false}; // the death screen opened
DeathPlace::Record g_alive;        // the last place the player was read standing

}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void NoteDeath() { g_died = true; }

void Unregister() {
	g_context = nullptr;
	g_memory = {}; g_alive = {}; g_died = false;
}

void Track(uint64_t session, uint32_t seed, int level, CollisionWorld::Position player, const std::vector<uint32_t>* corpses) {
	g_memory.Enter(session);
	if (g_died.exchange(false) && g_alive.seed) {
		g_memory.Died(g_alive);
		AsyncLog::InfoF(g_context, "[death] recorded level=%d at=%.0f,%.0f", g_alive.level, g_alive.position.x, g_alive.position.y);
	}
	if (corpses)
		if (const size_t gone = g_memory.Observe(*corpses, BodyState::Now().body != BodyState::Body::Down))
			AsyncLog::InfoF(g_context, "[death] %zu forgotten: its corpse is taken", gone);
	if (seed) g_alive = {seed, level, player};
}

std::vector<EntityModel::Entity> Landmarks(uint32_t seed, int level, CollisionWorld::Position player,
	const std::vector<EntityModel::Entity>& here) {
	const auto* death = seed ? g_memory.Find(seed) : nullptr;
	if (!death) return {};
	const Strings::Table& strings = Strings::Current();
	if (death->level == level) return {DeathPlace::Landmark(*death, strings.deathPlace)};
	auto known = TerrainService::MapPlaces(seed);
	known[level] = here;
	const auto step = DeathPlace::NextStep(level, death->level, known, player);
	if (!step) return {};
	auto entity = step->landmark;
	const auto next = NativeEntities::LevelName(static_cast<uint32_t>(step->next));
	// A way out is called after where it leads, as the scanner's exit keys have it.
	entity.name = DeathPlace::StepName(*step, step->waypoint || next.empty() ? step->landmark.name : next, next, strings);
	entity.nameKey.clear(); // composed, not a game string
	entity.category = EntityModel::Category::Corpse;
	return {entity};
}

}
