#include "place_discovery.h"
#include "terrain_service.h"

#include "async_log.h"
#include "exploration_store_service.h"
#include "generated/level_flags.h"
#include "item_audio.h"
#include "map_survey.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_level_exits.h"
#include "place_news.h"
#include "radar_config.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_readout.h"
#include "tomb_symbols.h"
#include "tutorial.h"

#include <windows.h>
#include <algorithm>
#include <mutex>
#include <set>
#include <string>
#include <utility>

namespace D2RAccess::PlaceDiscovery {
namespace {
std::mutex g_mutex;
const D2RL::PluginContext* g_context = nullptr;
bool g_placeAlerts = true;
// The level being surveyed and the one before it: the way back is not a find.
int g_surveyedLevel = 0, g_cameFrom = 0;
// Finds made just after arriving wait behind the area's banner, which interrupts (a tester,
// 2026-10-20: the Canyon of the Magi's waypoint, beside the arrival, was never heard).
constexpr uint64_t ArrivalHoldMs = 2500;
uint64_t g_arrivedAt = 0;
std::vector<std::string> g_heldFinds;
// Exits with no place of their own, the Kurast sewer stairs a new game shuts again: told once a game
// when they open, never stored (a tester, 2026-10-25: the lever's stairs logged no new exit).
std::set<std::pair<int, uint64_t>> g_revealedExits;
}

void Start(const D2RL::PluginContext* context) {
	g_context = context;
	g_placeAlerts = context ? RadarConfig::ReadEnabled(context, "[discoveries]").value_or(true) : true;
}

void NewGame() {
	std::lock_guard lock(g_mutex);
	g_surveyedLevel = g_cameFrom = 0;
	g_heldFinds.clear();
	g_revealedExits.clear();
}
}

namespace D2RAccess::TerrainService {
using namespace PlaceDiscovery;

std::vector<EntityRadar::Entity> KnownPlaces(int level, const std::vector<NativeRooms::Room>& rooms) {
	std::vector<EntityRadar::Entity> result;
	std::vector<ExploredStore::Place> places;
	ExplorationStore::WithPlaces(level, rooms, [&](const auto& stored, auto&) { places = stored; });
	for (const auto& place : places) {
		EntityRadar::Entity entity{place.id, static_cast<EntityRadar::Kind>(place.kind), {place.x, place.y}, place.name,
			place.identity, false, static_cast<EntityRadar::Category>(place.category), place.destination};
		// A quest object found in an earlier game is listed again, as the automap still shows
		// it (a tester, 2026-10-14); it was kept only to be announced once before.
		entity.questObject = entity.kind == EntityRadar::Kind::Object && entity.category == EntityRadar::Category::Quest;
		if (!entity.questObject && !MapSurvey::Fixed(entity)) continue; // written by a build that kept something else
		// The name in the language being played, whichever one it was found in.
		entity.nameKey = place.nameKey;
		if (auto text = NativeEntities::KeyText(place.nameKey); !text.empty()) entity.name = std::move(text);
		if (entity.name.empty()) entity.name = Strings::Current().exitUnnamed;
		TombSymbols::Mark(entity, Strings::Current());
		result.push_back(std::move(entity));
	}
	return result;
}

std::map<int, std::vector<EntityRadar::Entity>> MapPlaces(uint32_t seed) {
	const auto stored = ExplorationStore::AllPlaces(seed);
	std::map<int, std::vector<EntityRadar::Entity>> result;
	for (const auto& [level, places] : stored) for (const auto& place : places) {
		EntityRadar::Entity entity{place.id, static_cast<EntityRadar::Kind>(place.kind), {place.x, place.y}, place.name,
			place.identity, false, static_cast<EntityRadar::Category>(place.category), place.destination};
		if (!MapSurvey::Fixed(entity)) continue;
		entity.nameKey = place.nameKey;
		if (auto name = NativeEntities::KeyText(place.nameKey); !name.empty()) entity.name = std::move(name);
		TombSymbols::Mark(entity, Strings::Current());
		result[static_cast<int>(level)].push_back(std::move(entity));
	}
	return result;
}

void RememberPlaces(int level, const std::vector<NativeRooms::Room>& rooms, const std::vector<EntityRadar::Entity>& found) {
	// Stored by its plain name, said by the scanner's (a tomb with its symbol: a tester, 2026-10-20), a way out
	// by the area it leads to: "Den of Evil", not the sign's "To The Den of Evil".
	struct Found { ExploredStore::Place place; bool quest; std::string label; };
	const auto label = [](const EntityRadar::Entity& entity) {
		return entity.kind == EntityRadar::Kind::Exit && entity.destinationLevel
			? TargetReadout::Name(entity, NativeEntities::LevelName(entity.destinationLevel), Strings::Current()) : entity.name;
	};
	const bool town = Generated::FindLevelFlags(level).town;
	std::vector<Found> fixed;
	std::vector<std::pair<uint64_t, std::string>> opened; // revealed exits with no place: identity, label
	for (const auto& entity : found) {
		const bool quest = EntityRadar::QuestSource(entity);
		if (!quest && !MapSurvey::Fixed(entity)) {
			if (entity.kind == EntityRadar::Kind::Exit && entity.category == EntityRadar::Category::Exit && !entity.placeId
				&& entity.unit == static_cast<uint8_t>(NativeActions::Unit::Object))
				opened.emplace_back(NativeLevelExits::Identity(entity.position), label(entity));
			continue;
		}
		// A quest object is known by where it stands; a Cairn Stone by its name without the symbol.
		fixed.push_back({{entity.id, entity.placeId ? entity.placeId : NativeLevelExits::Identity(entity.position),
			entity.position.x, entity.position.y, entity.destinationLevel, entity.worldName.empty() ? entity.name : entity.worldName,
			static_cast<uint8_t>(entity.kind), static_cast<uint8_t>(entity.category), entity.nameKey}, quest, label(entity)});
	}
	std::vector<std::string> finds;
	ExplorationStore::WithPlaces(level, rooms, [&](std::vector<ExploredStore::Place>& known, std::vector<uint64_t>&) {
		std::lock_guard lock(g_mutex);
		const uint64_t now = GetTickCount64();
		if (g_surveyedLevel != level) {
			g_cameFrom = g_surveyedLevel; g_surveyedLevel = level;
			g_arrivedAt = now;
			g_heldFinds.clear();
		}
		const bool onArrival = now - g_arrivedAt < ArrivalHoldMs;
		for (const auto& [place, quest, name] : fixed) {
			const auto novelty = ExploredStore::Classify(known, place, static_cast<uint32_t>(g_cameFrom));
			const bool namesake = quest && ExploredStore::Namesake(known, place);
			if (!ExploredStore::MergePlaces(known, {place}) || novelty == ExploredStore::Novelty::Known) continue;
			const bool wayBack = novelty == ExploredStore::Novelty::WayBack;
			AsyncLog::InfoF(g_context, "[terrain] place remembered level=%d at=%.0f,%.0f category=%u to=%u places=%zu name=%s%s", level,
				place.x, place.y, place.category, place.destination, known.size(), place.name.c_str(),
				wayBack ? " (way back)" : namesake ? " (quest, namesake)" : quest ? " (quest)" : "");
			if (wayBack || namesake || !g_placeAlerts) continue;
			if (!PlaceNews::Worth(town, static_cast<EntityRadar::Category>(place.category), quest, onArrival)) {
				ScreenReader::Withhold(name, "place found", onArrival ? "settling in" : "no change");
				continue;
			}
			const auto& strings = Strings::Current();
			const bool exit = static_cast<EntityRadar::Category>(place.category) == EntityRadar::Category::Exit;
			char phrase[200]{};
			std::snprintf(phrase, sizeof(phrase), quest ? strings.placeFoundQuest : exit ? strings.placeFoundExit : strings.placeFound,
				name.c_str());
			finds.emplace_back(phrase);
		}
		for (const auto& [identity, name] : opened) {
			if (!g_revealedExits.emplace(level, identity).second) continue;
			AsyncLog::InfoF(g_context, "[terrain] exit revealed level=%d name=%s (this game only)", level, name.c_str());
			if (!g_placeAlerts) continue;
			char phrase[200]{};
			std::snprintf(phrase, sizeof(phrase), Strings::Current().placeFoundExit, name.c_str());
			finds.emplace_back(phrase);
		}
		// They wait for the tutorial's words too, which they had broken into (the user, 2026-10-21).
		if (onArrival || Tutorial::Busy()) {
			g_heldFinds.insert(g_heldFinds.end(), finds.begin(), finds.end());
			finds.clear();
		} else if (!g_heldFinds.empty()) {
			finds.insert(finds.begin(), g_heldFinds.begin(), g_heldFinds.end());
			g_heldFinds.clear();
		}
	});
	for (const auto& phrase : finds) ScreenReader::Tell(phrase, {"place found"});
	if (!finds.empty()) ItemAudio::PlayDiscovery();
}

void ForgetGoneQuestPlaces(int level, const std::vector<NativeRooms::Room>& rooms, const std::vector<EntityRadar::Entity>& present,
	const std::function<bool(CollisionWorld::Position)>& covered) {
	ExplorationStore::WithPlaces(level, rooms, [&](std::vector<ExploredStore::Place>& places, std::vector<uint64_t>& gone) {
		std::erase_if(places, [&](const ExploredStore::Place& place) {
			if (static_cast<EntityRadar::Kind>(place.kind) != EntityRadar::Kind::Object
				|| static_cast<EntityRadar::Category>(place.category) != EntityRadar::Category::Quest || !covered({place.x, place.y})) return false;
			if (std::any_of(present.begin(), present.end(), [&](const EntityRadar::Entity& entity) {
					return entity.kind == EntityRadar::Kind::Object && EntityRadar::QuestSource(entity)
						&& NativeLevelExits::Identity(entity.position) == place.identity; })) return false;
			gone.push_back(place.identity);
			AsyncLog::InfoF(g_context, "[terrain] quest place gone level=%d at=%.0f,%.0f name=%s", level, place.x, place.y, place.name.c_str());
			return true;
		});
	});
}

bool PlaceAlerts() { return g_placeAlerts; }
void SetPlaceAlerts(bool enabled) { g_placeAlerts = enabled; }
}
