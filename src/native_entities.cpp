#include "native_entities.h"
#include "native_entities_bosses.h"
#include "native_entities_exits.h"
#include "native_entities_monsters.h"
#include "native_entities_objects.h"
#include "native_entities_players.h"
#include "native_entities_reads.h"
#include "native_entities_support.h"
#include "native_entities_town.h"
#include "entity_layout.h"
#include "ground_item_layout.h"
#include "localization.h"
#include "native_ground_items.h"
#include "native_memory.h"
#include "ui_text.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <unordered_set>
#include <utility>

// The walk through the rooms, what every read notes beside its list, and the small lookups. What a unit is, is
// for the parts: native_entities_monsters, _town, _bosses, _players, _objects and _exits.
namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitType, GroundItemLayout::UnitClass, GroundItemLayout::UnitId, GroundItemLayout::UnitMode,
	GroundItemLayout::UnitData, GroundItemLayout::UnitPath, GroundItemLayout::UnitNext, GroundItemLayout::StaticX,
	GroundItemLayout::StaticY, GroundItemLayout::RoomNeighbors, GroundItemLayout::RoomNeighborCount,
	GroundItemLayout::RoomFirstUnit, GroundItemLayout::MaxRooms, GroundItemLayout::MaxUnits,
	GroundItemLayout::MaxTableRows, GroundItemLayout::PositionScale;
using NativeMemory::Peek;
// What the reads found beside their lists, for whoever asks later. Only the walk below writes it.
std::mutex g_usableMutex;
UsableCorpses g_usable;
constexpr uint32_t NoClass = UINT32_MAX;
std::atomic<uint32_t> g_playerClass{NoClass};
std::mutex g_deadMutex;
std::vector<uint32_t> g_deadMonsters, g_lastDead;
void NoteDead(uint32_t id, std::vector<uint32_t>& found) {
	found.push_back(id);
	std::lock_guard lock(g_deadMutex);
	if (g_deadMonsters.size() < MaxUnits && std::find(g_deadMonsters.begin(), g_deadMonsters.end(), id) == g_deadMonsters.end())
		g_deadMonsters.push_back(id);
}
}

bool Initialize(const D2RL::PluginContext* context) {
	if (!context) {
		{ std::lock_guard lock(g_usableMutex); g_usable = {}; }
		g_playerClass = NoClass;
	}
	return VerifySupport(context);
}
std::optional<uint32_t> FilledSockets(uintptr_t unit) {
	const NativeMemory::ReadScope scope;
	uint32_t type = 0, id = 0, magic = 0, ownerId = 0, count = 0;
	uintptr_t inventory = 0, owner = 0;
	if (!Verified().sockets || !unit || !Peek(unit + UnitType, type) || type != GroundItemLayout::ItemUnitType
		|| !Peek(unit + UnitId, id) || !InventoryOf(unit, inventory)) return std::nullopt;
	if (!inventory) return 0u; // an item that never held anything has no inventory
	if (!Peek(inventory, magic) || magic != InventoryMagic || !Peek(inventory + InventoryOwner, owner) || owner != unit
		|| !Peek(inventory + InventoryLinkId, ownerId) || ownerId != id
		|| !Peek(inventory + InventoryItemCount, count) || count > MaxSockets) return std::nullopt;
	return count;
}
bool ReadPlayer(uintptr_t player, uintptr_t tablesAddress, uint32_t playerId, uint64_t session, std::vector<EntityRadar::Entity>& output,
	const Reach& reach, const People& people) {
	const NativeMemory::ReadScope scope;
	output.clear();
	{ std::lock_guard lock(g_deadMutex); g_lastDead.clear(); }
	uint32_t type = 0, id = 0;
	uintptr_t path = 0, room = 0;
	Tables tables;
	if (!player || !Peek(player + UnitType, type) || type != GroundItemLayout::PlayerType || !Peek(player + UnitId, id) || id != playerId
		|| !Peek(player + UnitPath, path) || !path || !Peek(path + PathRoom, room) || !room
		|| !tablesAddress || !Peek(tablesAddress + MonStats, tables.monsters) || !tables.monsters
		|| !Peek(tablesAddress + MonStatCount, tables.monsterCount) || tables.monsterCount > MaxTableRows
		|| !Peek(tablesAddress + Objects, tables.objects) || !tables.objects
		|| !Peek(tablesAddress + ObjectCount, tables.objectCount) || tables.objectCount > MaxTableRows) return false;
	// Level names are a refinement: without the table, exits still sound and get the generic name.
	if (!Peek(tablesAddress + Levels, tables.levels) || !Peek(tablesAddress + LevelCount, tables.levelCount) || tables.levelCount > MaxTableRows)
		tables.levels = 0, tables.levelCount = 0;
	if (tables.levels) tables.levelKeys = &LevelKeys(tables.levels, tables.levelCount);
	std::vector<uintptr_t> rooms{room};
	uintptr_t neighbors = 0;
	uint32_t count = 0;
	if (!Peek(room + RoomNeighbors, neighbors) || !Peek(room + RoomNeighborCount, count) || count > MaxRooms) return false;
	std::array<uintptr_t, MaxRooms> adjacent{};
	if (count && !NativeMemory::Copy(neighbors, adjacent.data(), count * sizeof(uintptr_t))) return false;
	// The far side of a level passage is a neighbour room too, and it belongs to
	// the other level: its units - that level's own exits above all - would be
	// offered here, thousands of subtiles away behind solid ground. Without a
	// readable level the walk stays as it was.
	const uintptr_t level = RoomLevel(room);
	if (uint32_t levelId = 0; level && Peek(level + LevelId, levelId)) NoteGameLevel(session, levelId);
	for (size_t i = 0; i < count; ++i) {
		if (!adjacent[i] || std::find(rooms.begin(), rooms.end(), adjacent[i]) != rooms.end()) continue;
		if (level && RoomLevel(adjacent[i]) != level) continue;
		rooms.push_back(adjacent[i]);
	}
	// The scanner's read goes on through every loaded room of this level, as the
	// walk for other players does. A room past the ring that cannot be read is
	// passed over; it never fails the ring's read.
	const size_t ring = rooms.size();
	for (size_t i = 0; reach.wholeLevel && i < rooms.size(); ++i) {
		uintptr_t list = 0;
		uint32_t listCount = 0;
		std::array<uintptr_t, MaxRooms> next{};
		if (!Peek(rooms[i] + RoomNeighbors, list) || !Peek(rooms[i] + RoomNeighborCount, listCount) || listCount > MaxRooms
			|| (listCount && !NativeMemory::Copy(list, next.data(), listCount * sizeof(uintptr_t)))) continue;
		for (size_t n = 0; n < listCount && rooms.size() < MaxLoadedRooms; ++n)
			if (next[n] && (!level || RoomLevel(next[n]) == level)
				&& std::find(rooms.begin(), rooms.end(), next[n]) == rooms.end()) rooms.push_back(next[n]);
	}
	std::unordered_set<uintptr_t> visited;
	std::vector<EntityRadar::Entity> entities;
	const auto pierce = PlayerPierce(player);
	std::vector<TownNpcs::Live> liveNpcs;
	std::vector<QuestBosses::Live> liveBosses;
	std::vector<uint32_t> dead;
	std::vector<uint32_t> loadedPlayers; // any mode: the roster must not place a loaded unit again
	std::unordered_set<uint32_t> pets;
	const auto allPets = NativePets::All();
	if (allPets) for (const auto& pet : *allPets) pets.insert(pet.id);
	UsableCorpses usable;
	uint32_t playerClass = 0;
	const bool classRead = Peek(player + UnitClass, playerClass);
	if (classRead) g_playerClass = playerClass;
	const bool readCorpses = Verified().usableCorpses && classRead && DynamicPosition(player, room, usable.player);
	usable.skillReady = readCorpses && CorpseSkillReady(playerClass, playerId, allPets ? *allPets : std::vector<NativePets::Pet>{});
	usable.playerId = playerId;
	usable.readMs = GetTickCount64();
	for (size_t r = 0; r < rooms.size(); ++r) {
		const uintptr_t candidateRoom = rooms[r];
		const bool past = r >= ring;
		uintptr_t unit = 0;
		if (!Peek(candidateRoom + RoomFirstUnit, unit)) { if (past) continue; return false; }
		while (unit) {
			if (visited.size() >= MaxUnits || !visited.insert(unit).second) { if (past) break; return false; }
			uint32_t unitType = 0;
			if (!Peek(unit + UnitType, unitType)) { if (past) break; return false; }
			if (uint32_t unitId = 0; unitType == GroundItemLayout::PlayerType && Peek(unit + UnitId, unitId)) loadedPlayers.push_back(unitId);
			EntityRadar::Entity entity;
			if (unitType == MonsterType) { if (const auto deadId = DeadMonster(unit)) NoteDead(*deadId, dead); NoteQuestBoss(unit, candidateRoom, session, liveBosses); }
			if (CollisionWorld::Position at; readCorpses && !past && unitType == MonsterType
				&& UsableCorpse(unit, tablesAddress, tables) && DynamicPosition(unit, candidateRoom, at))
				if (uint32_t corpseId = 0; Peek(unit + UnitId, corpseId)) {
					usable.corpses.push_back(at);
					usable.ids.push_back(corpseId);
				}
			if ((people.corpses && unitType == GroundItemLayout::PlayerType && ReadPlayerCorpse(unit, candidateRoom, playerId, people.players, entity))
				|| (people.players && unitType == GroundItemLayout::PlayerType && ReadOtherPlayer(unit, candidateRoom, playerId, entity))
				|| (unitType == MonsterType && ReadMonster(unit, candidateRoom, tables, pierce, pets, entity))
				|| (unitType == ObjectType && ReadObject(unit, candidateRoom, tables, session, entity))
				|| (unitType == WarpType && ReadWarp(unit, candidateRoom, tables, entity))) {
				if (unitType == MonsterType && entity.kind == EntityRadar::Kind::Npc) {
					uint32_t classId = 0;
					if (Peek(unit + UnitClass, classId)) liveNpcs.push_back({entities.size(), classId});
				}
				entity.unit = static_cast<uint8_t>(unitType);
				entities.push_back(std::move(entity));
			}
			if (!Peek(unit + UnitNext, unit)) { if (past) break; return false; }
		}
	}
	if (reach.distantExits) AddDistantExits(room, tables, entities);
	if (reach.levelBearings) AddLevelBearings(room, tables, entities);
	if (reach.townNpcs && level)
		AddTownNpcs(room, level, std::vector<uintptr_t>(rooms.begin(), rooms.begin() + ring), tables, liveNpcs, session,
			people.roster && OthersInGame(people.roster, playerId), entities);
	if (reach.questBosses && QuestBossesListed() && level) AddQuestBosses(room, level, liveBosses, session, entities);
	if (people.players && people.roster && OthersInGame(people.roster, playerId)) ReadLoadedPlayers(rooms, rooms.size(), level, playerId, loadedPlayers, entities);
	if (uint32_t levelId = 0; people.players && people.roster && level && Peek(level + LevelId, levelId))
		ReadRoster(people.roster, playerId, levelId, loadedPlayers, entities);
	output = std::move(entities);
	{ std::lock_guard lock(g_deadMutex); g_lastDead = std::move(dead); }
	{
		std::lock_guard lock(g_usableMutex);
		g_usable = std::move(usable);
	}
	return true;
}
std::vector<uint32_t> TakeDeadMonsters() {
	std::lock_guard lock(g_deadMutex);
	return std::exchange(g_deadMonsters, {});
}
std::vector<uint32_t> LastDeadMonsters() {
	std::lock_guard lock(g_deadMutex);
	return g_lastDead;
}
UsableCorpses LastUsableCorpses() {
	std::lock_guard lock(g_usableMutex);
	return g_usable;
}
std::optional<uint32_t> LastPlayerClass() {
	const uint32_t playerClass = g_playerClass.load();
	return playerClass == NoClass ? std::nullopt : std::optional<uint32_t>(playerClass);
}

bool Read(uint32_t playerId, uint64_t session, std::vector<EntityRadar::Entity>& output, const Reach& reach) {
	uintptr_t player = 0, tables = 0;
	if (!Verified().base || !NativeGroundItems::RuntimeRoots(player, tables)) { output.clear(); return false; }
	uintptr_t roster = 0;
	if (Verified().roster && !Peek(Verified().base + RosterHead, roster)) roster = 0;
	return ReadPlayer(player, tables, playerId, session, output, reach, {Verified().corpses, Verified().players, roster});
}

bool ReadLayout(uint32_t playerId, bool neighbours, NativeLevelExits::Layout& layout) {
	const NativeMemory::ReadScope scope;
	layout = {};
	uintptr_t player = 0, tables = 0, path = 0, room = 0;
	uint32_t type = 0, id = 0;
	if (!Verified().base || !NativeGroundItems::RuntimeRoots(player, tables) || !player
		|| !Peek(player + UnitType, type) || type != GroundItemLayout::PlayerType
		|| !Peek(player + UnitId, id) || id != playerId
		|| !Peek(player + UnitPath, path) || !path || !Peek(path + PathRoom, room) || !room) return false;
	return NativeLevelExits::ReadLayout(room, neighbours, layout);
}

namespace {
bool ReadLevelTable(Tables& tables) {
	uintptr_t player = 0, tablesAddress = 0;
	return Verified().base && NativeGroundItems::RuntimeRoots(player, tablesAddress) && tablesAddress
		&& Peek(tablesAddress + Levels, tables.levels) && tables.levels
		&& Peek(tablesAddress + LevelCount, tables.levelCount) && tables.levelCount <= MaxTableRows;
}
}

std::string LevelName(uint32_t levelId) {
	const NativeMemory::ReadScope scope;
	Tables tables;
	return ReadLevelTable(tables) ? LevelText(tables, levelId, LevelNameKey) : std::string{};
}

std::string KeyText(std::string_view key) {
	return key.empty() ? std::string{} : UiText::Clean(Localization::Text(key));
}
}
