#include "map_survey_log.h"

#include "async_log.h"
#include "level_areas.h"
#include "native_drlg.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_world.h"

#include <cstdio>
#include <string>

namespace D2RAccess::MapSurveyService {
namespace {
using Play::Lifecycle;

// The level the area list was last logged for; diagnostics only.
int                        g_areaLevel = 0;
uint64_t                   g_areaSession = 0;
// How many town NPCs were last logged, and where; diagnostics only.
int                        g_townNpcLevel = 0;
uint64_t                   g_townNpcSession = 0;
size_t                     g_townNpcCount = 0, g_townNpcSeen = 0;
}

void LogAreas(const D2RL::PluginContext* context, const Lifecycle& state) {
	if (state.level == g_areaLevel && state.session == g_areaSession) return;
	g_areaLevel = state.level; g_areaSession = state.session;
	std::vector<NativeLevelAreas::Area> areas;
	if (!NativeDrlg::Available() || !NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas)) {
		AsyncLog::Info(context, "[areas] unavailable");
		return;
	}
	std::string built;
	for (const auto& area : areas) {
		char entry[80]{};
		std::snprintf(entry, sizeof(entry), " %u@%d,%d %dx%d/%zur", area.level,
			area.tileX, area.tileY, area.tileWidth, area.tileHeight, area.rooms);
		built += entry;
	}
	AsyncLog::InfoF(context, "[areas] level %d, %zu built:%s", state.level, areas.size(), built.c_str());
	for (const auto& crossing : LevelAreas::Neighbours(areas, static_cast<uint32_t>(state.level)))
		AsyncLog::InfoF(context, "[areas] crossing to level %u at %.0f,%.0f gap=%d tiles",
			crossing.level, crossing.position.x, crossing.position.y, crossing.gapTiles);
}

void LogTownNpcs(const D2RL::PluginContext* context, const Lifecycle& state, const std::vector<EntityRadar::Entity>& townNpcs, size_t seen) {
	if (state.level == g_townNpcLevel && state.session == g_townNpcSession && townNpcs.size() == g_townNpcCount
		&& seen == g_townNpcSeen) return;
	g_townNpcLevel = state.level; g_townNpcSession = state.session; g_townNpcCount = townNpcs.size(); g_townNpcSeen = seen;
	if (townNpcs.empty()) return;
	std::string listed;
	for (const auto& npc : townNpcs) {
		char entry[96]{};
		std::snprintf(entry, sizeof(entry), " %s@%.0f,%.0f/%s", npc.name.c_str(), npc.position.x, npc.position.y,
			npc.id == npc.placeId ? "spawn" : "unit");
		listed += entry;
	}
	AsyncLog::InfoF(context, "[survey] town NPCs on level %d: %zu, %zu seen:%s; presets row x count:%s", state.level,
		townNpcs.size(), seen, listed.c_str(), NativeEntities::TownPresets().c_str());
}
}
