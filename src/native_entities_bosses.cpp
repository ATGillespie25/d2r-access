#include "native_entities.h"
#include "native_entities_bosses.h"
#include "native_entities_reads.h"
#include "native_entities_support.h"
#include "async_log.h"
#include "entity_layout.h"
#include "generated/level_flags.h"
#include "localization.h"
#include "native_memory.h"
#include "native_preset_map.h"
#include "native_quest_flags.h"
#include "ui_text.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <unordered_set>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitClass, GroundItemLayout::UnitMode,
	GroundItemLayout::UnitData;
using NativeMemory::Peek;
std::atomic<bool> g_questBosses{true};
std::atomic<bool> g_questBossesEverywhere{false}; // listed from the spawn before the boss is ever loaded
std::mutex g_questBossMutex;
QuestBosses::Defeated g_questDefeated;
QuestBosses::Seen g_questSeen; // loaded alive once this game: listed from then on, wherever the player is
uint64_t g_questBossLogSession = 0;
std::unordered_set<std::string> g_questBossLogged; // each level's preset summary, logged once a game
// The spawns are walked again at most this often: the level's maps do not change while the
// player stays, and the walk covers every room of the level.
constexpr uint64_t QuestBossSpawnRefreshMs = 2000;
struct QuestBossSpawns { uint64_t session = 0, readMs = 0; uintptr_t level = 0; std::vector<QuestBosses::Spawn> spawns; };
QuestBossSpawns g_questBossSpawns; // under g_questBossMutex
}

void NoteQuestBoss(uintptr_t unit, uintptr_t room, uint64_t session, std::vector<QuestBosses::Live>& live) {
	uint32_t classId = 0, mode = 0;
	uintptr_t data = 0;
	uint16_t rarity = 0;
	if (!Peek(unit + UnitClass, classId) || std::none_of(QuestBosses::Bosses.begin(), QuestBosses::Bosses.end(),
			[&](const QuestBosses::Boss& boss) { return boss.rows->monster == classId; })
		|| !Peek(unit + UnitMode, mode)) return;
	if (Peek(unit + UnitData, data) && data) (void)Peek(data + MonRarityFlags, rarity);
	const auto boss = QuestBosses::LiveUnit(classId, (rarity & MonSuperUnique) != 0);
	if (!boss) return;
	if (mode == MonsterDeath || mode == MonsterDead) {
		std::lock_guard lock(g_questBossMutex);
		g_questDefeated.Note(session, *boss);
	} else if (CollisionWorld::Position at; DynamicPosition(unit, room, at)) {
		live.push_back({*boss, at});
		std::lock_guard lock(g_questBossMutex);
		g_questSeen.Note(session, *boss);
	}
}
void AddQuestBosses(uintptr_t room, uintptr_t level, const std::vector<QuestBosses::Live>& live, uint64_t session,
	std::vector<EntityModel::Entity>& entities) {
	const auto name = [](size_t boss) { return UiText::Clean(Localization::Text(QuestBosses::Bosses[boss].rows->nameKey)); };
	const auto defeated = [session](size_t boss) { return g_questDefeated.Has(session, boss); };
	const uint64_t now = GetTickCount64();
	std::lock_guard lock(g_questBossMutex);
	auto& cached = g_questBossSpawns;
	if (cached.session != session || cached.level != level || now - cached.readMs >= QuestBossSpawnRefreshMs) {
		uint32_t levelId = 0;
		std::vector<NativePresetMap::Map> maps;
		// Towns hold Nihlathak's town marker; no kill quest's boss is in a town.
		if (!Peek(level + LevelId, levelId) || Generated::FindLevelFlags(static_cast<int32_t>(levelId)).town
			|| !NativePresetMap::ReadLevel(room, maps)) return;
		std::vector<QuestBosses::MapPiece> pieces;
		for (const auto& map : maps) pieces.push_back({map.path, map.tileX, map.tileY});
		cached = {session, now, level, QuestBosses::Spawns(pieces)};
		if (session != g_questBossLogSession) { g_questBossLogSession = session; g_questBossLogged.clear(); }
		std::string summary;
		for (const auto& spawn : cached.spawns) {
			const int row = QuestBosses::Bosses[spawn.boss].questRow;
			char text[160]{};
			std::snprintf(text, sizeof(text), " %s at %.0f,%.0f (quest row %d %s)", QuestBosses::Bosses[spawn.boss].rows->nameKey,
				spawn.position.x, spawn.position.y, row, QuestBosses::Open(NativeQuestFlags::Read(row)) ? "open" : "done");
			summary += text;
		}
		if (!summary.empty() && Verified().log) {
			summary = "[quest-bosses] level " + std::to_string(levelId) + " (" + std::to_string(maps.size()) + " maps):" + summary;
			if (g_questBossLogged.insert(summary).second) AsyncLog::Info(Verified().log, summary.c_str());
		}
	}
	// Listed once perceived, as any monster is: a sighted player does not see the boss before
	// its unit is loaded (bfbeast, 2026-12-11: Shenk heard from outside Harrogath).
	const auto seen = [session](size_t boss) { return g_questSeen.Has(session, boss); };
	QuestBosses::Add(QuestBosses::Perceived(cached.spawns, live, seen, g_questBossesEverywhere), live, NativeQuestFlags::Read,
		defeated, name, entities);
}

bool QuestBossesListed() { return g_questBosses.load(); }
void SetQuestBossesListed(bool on) { g_questBosses = on; }
bool QuestBossesEverywhere() { return g_questBossesEverywhere.load(); }
void SetQuestBossesEverywhere(bool on) { g_questBossesEverywhere = on; }
}
