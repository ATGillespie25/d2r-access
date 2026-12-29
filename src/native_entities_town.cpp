#include "native_entities.h"
#include "native_entities_monsters.h"
#include "native_entities_support.h"
#include "native_entities_town.h"
#include "entity_layout.h"
#include "generated/level_flags.h"
#include "native_level_exits.h"
#include "native_memory.h"
#include "native_quest_flags.h"
#include "npc_spawn_rules.h"
#include <map>
#include <mutex>
#include <optional>
#include <unordered_set>
#include <utility>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using NativeMemory::Peek;
std::mutex g_townPresetsMutex;
std::string g_townPresets;
std::vector<uint64_t> g_goneTownNpcs;
std::mutex g_gameLevelsMutex;
NpcSpawnRules::GameLevels g_gameLevels; // every level the player's reads have been in, this game
}

void NoteGameLevel(uint64_t session, uint32_t level) {
	std::lock_guard lock(g_gameLevelsMutex);
	g_gameLevels.Note(session, static_cast<int>(level));
}
void AddTownNpcs(uintptr_t room, uintptr_t level, const std::vector<uintptr_t>& around, const Tables& tables,
	const std::vector<TownNpcs::Live>& liveNpcs, uint64_t session, bool shared, std::vector<EntityRadar::Entity>& entities) {
	uint32_t levelId = 0;
	std::vector<NativeLevelExits::MonsterPreset> presets;
	std::vector<NativeLevelExits::ObjectPreset> objects;
	if (!Peek(level + LevelId, levelId) || !Generated::FindLevelFlags(static_cast<int32_t>(levelId)).town
		|| !NativeLevelExits::ReadMonsters(room, presets, Verified().unbuilt, &objects)) return;
	std::unordered_set<uintptr_t> aroundRooms;
	for (const auto aroundRoom : around)
		if (uintptr_t extended = 0; Peek(aroundRoom + RoomExtended, extended) && extended) aroundRooms.insert(extended);
	std::vector<TownNpcs::Spawn> spawns;
	spawns.reserve(presets.size());
	for (const auto& preset : presets) spawns.push_back({preset.monster, preset.position, aroundRooms.contains(preset.room)});
	// NPCs a marker object places, where the game's own test for it would spawn them (Jerhyn, Natalya).
	std::vector<TownNpcs::Marker> markers;
	for (const auto& object : objects) markers.push_back({object.object, object.position, aroundRooms.contains(object.room)});
	const NpcSpawnRules::ThisGame game{[session](int entered) {
		std::lock_guard lock(g_gameLevelsMutex);
		return g_gameLevels.Entered(session, entered);
	}, shared};
	const TownNpcs::SpawnTest test = [&game](int initFn) { return NpcSpawnRules::Spawns(initFn, NativeQuestFlags::Read, game); };
	const auto placed = TownNpcs::MarkerSpawns(markers, test);
	spawns.insert(spawns.end(), placed.begin(), placed.end());
	auto gone = TownNpcs::MarkersGone(markers, test);
	// A row placed twice is not listed: the log tells which NPC that was (a tester, 2026-10-20: Natalya).
	std::map<uint32_t, int> counts;
	for (const auto& spawn : spawns) ++counts[spawn.monster];
	std::string summary;
	for (const auto& [monster, count] : counts)
		if (!NpcName(tables, monster).empty()) summary += " " + std::to_string(monster) + "x" + std::to_string(count);
	{ std::lock_guard lock(g_townPresetsMutex); g_townPresets = std::move(summary); g_goneTownNpcs = std::move(gone); }
	TownNpcs::Merge(spawns, liveNpcs, [&](uint32_t monster) { return NpcName(tables, monster); }, entities);
}

std::vector<uint64_t> GoneTownNpcs() {
	std::lock_guard lock(g_townPresetsMutex);
	return g_goneTownNpcs;
}
std::string TownPresets() {
	std::lock_guard lock(g_townPresetsMutex);
	return g_townPresets;
}
}
