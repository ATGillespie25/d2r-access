#include "native_entities_exits.h"
#include "native_entities_support.h"
#include "async_log.h"
#include "entity_layout.h"
#include "level_areas.h"
#include "native_drlg.h"
#include "native_level_areas.h"
#include "native_level_exits.h"
#include "native_memory.h"
#include "native_quest_flags.h"
#include "speech_strings.h"
#include "tomb_symbols.h"
#include <algorithm>
#include <array>
#include <mutex>
#include <string>
#include <unordered_set>
#include <utility>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitClass, GroundItemLayout::UnitId, GroundItemLayout::RoomNeighbors, GroundItemLayout::RoomNeighborCount,
	GroundItemLayout::MaxRooms;
using NativeMemory::Peek;
// Each stair's LvlWarp row is logged once, so a log tells from where it was taken (a tester, 2026-10-24).
std::mutex g_warpsMutex;
std::unordered_set<uint64_t> g_warpsLogged;
// Unread flags keep the tower's ways quest ways, as before the flags were known.
bool TowerQuestRunning() {
	const auto flags = NativeQuestFlags::Read(EntityRadar::TowerQuestRow);
	return !flags || EntityRadar::QuestRunning(*flags);
}
// The other level a room's walk-through (NoInteract) warp leads to, once the game has linked it;
// zero otherwise. The OpenWarp stairs and trapdoors take the player through that warp.
uint32_t WalkThroughDestination(uintptr_t room) {
	uintptr_t roomEx = 0, node = 0, here = 0;
	uint32_t from = 0;
	if (!Peek(room + RoomExtended, roomEx) || !roomEx || !Peek(roomEx + RoomWarpNodes, node)) return 0;
	if (Peek(roomEx + ExtendedLevel, here) && here) (void)Peek(here + LevelId, from);
	for (size_t i = 0; node && i < MaxWarpNodes; ++i) {
		uintptr_t row = 0, destination = 0, level = 0;
		int32_t active = 0;
		uint32_t noInteract = 0, levelId = 0;
		if (!Peek(node + WarpNodeRow, row) || !row) return 0;
		if (Peek(row + LvlWarpNoInteract, noInteract) && noInteract && Peek(node + WarpNodeActive, active) && active
			&& Peek(node + WarpNodeDestination, destination) && destination && Peek(destination + ExtendedLevel, level) && level
			&& Peek(level + LevelId, levelId) && levelId && levelId != from) return levelId;
		if (!Peek(node + WarpNodeNext, node)) return 0;
	}
	return 0;
}
// The stair's row as the game uses it, once per unit: its ExitWalk, Offset and select box, so the
// side a stair is taken from can be matched to its row (the `0x40 a=5 b=<unit>` action line).
void LogWarp(const EntityRadar::Entity& entity, uint32_t warpId, uintptr_t row) {
	{
		std::lock_guard lock(g_warpsMutex);
		if (!Verified().log || !g_warpsLogged.insert(entity.placeId ^ (static_cast<uint64_t>(entity.id) << 40)).second) return;
	}
	std::array<int32_t, 4> select{};
	std::array<int32_t, 2> walk{}, offset{};
	uint8_t direction = 0;
	if (!NativeMemory::Copy(row + LvlWarpSelect, select.data(), sizeof select) || !NativeMemory::Copy(row + LvlWarpExitWalk, walk.data(), sizeof walk)
		|| !NativeMemory::Copy(row + LvlWarpOffset, offset.data(), sizeof offset) || !Peek(row + LvlWarpDirection, direction)) return;
	AsyncLog::InfoF(Verified().log, "[exit] unit=%u warp=%u row=%s to=%u at=%.0f,%.0f walk=%d,%d offset=%d,%d select=%d,%d,%d,%d dir=%c",
		entity.id, warpId, CString(row + LvlWarpName, LvlWarpNameBytes).c_str(), entity.destinationLevel, entity.position.x, entity.position.y,
		walk[0], walk[1], offset[0], offset[1], select[0], select[1], select[2], select[3], direction >= ' ' && direction < 0x7F ? direction : '?');
}
}

uint32_t OpenedWarpDestination(uintptr_t room) {
	if (const uint32_t levelId = WalkThroughDestination(room)) return levelId;
	uintptr_t neighbors = 0;
	uint32_t count = 0;
	std::array<uintptr_t, MaxRooms> adjacent{};
	if (!Peek(room + RoomNeighbors, neighbors) || !Peek(room + RoomNeighborCount, count) || count > MaxRooms
		|| (count && !NativeMemory::Copy(neighbors, adjacent.data(), count * sizeof(uintptr_t)))) return 0;
	for (size_t n = 0; n < count; ++n)
		if (adjacent[n] && adjacent[n] != room)
			if (const uint32_t levelId = WalkThroughDestination(adjacent[n])) return levelId;
	return 0;
}
void LogUnfolded(const EntityRadar::Entity& entity, uint32_t classId) {
	{
		std::lock_guard lock(g_warpsMutex);
		if (!Verified().log || !g_warpsLogged.insert(entity.placeId ^ (static_cast<uint64_t>(entity.id) << 40)).second) return;
	}
	AsyncLog::InfoF(Verified().log, "[exit] unit=%u object=%u opened: to=%u \"%s\" at=%.0f,%.0f",
		entity.id, classId, entity.destinationLevel, entity.name.c_str(), entity.position.x, entity.position.y);
}
bool ReadWarp(uintptr_t unit, uintptr_t room, const Tables& tables, EntityRadar::Entity& entity) {
	uint32_t classId = 0;
	uintptr_t roomEx = 0, node = 0, row = 0;
	if (!Peek(unit + UnitClass, classId) || !Peek(unit + UnitId, entity.id) || !StaticPosition(unit, room, entity.position)
		|| !Peek(room + RoomExtended, roomEx) || !roomEx || !Peek(roomEx + RoomWarpNodes, node)) return false;
	const uint32_t warpId = classId & WarpIdMask;
	for (size_t i = 0; node && i < MaxWarpNodes; ++i) {
		uint32_t id = 0;
		if (!Peek(node + WarpNodeRow, row) || !row || !Peek(row + LvlWarpId, id)) return false;
		if (id == warpId) break;
		row = 0;
		if (!Peek(node + WarpNodeNext, node)) return false;
	}
	int32_t active = 0;
	uint32_t noInteract = 0;
	if (!row || !Peek(node + WarpNodeActive, active) || !active || !Peek(row + LvlWarpNoInteract, noInteract) || noInteract) return false;
	entity.kind = EntityRadar::Kind::Exit;
	entity.category = EntityRadar::Category::Exit;
	entity.placeId = NativeLevelExits::Identity(entity.position);
	uintptr_t destination = 0, level = 0;
	uint32_t levelId = 0;
	if (Peek(node + WarpNodeDestination, destination) && destination && Peek(destination + ExtendedLevel, level) && level
		&& Peek(level + LevelId, levelId)) {
		entity.name = LevelText(tables, levelId, LevelWarpKey);
		entity.nameKey = LevelKey(tables, levelId, LevelWarpKey);
		entity.destinationLevel = levelId;
		// Loaded, the warp replaces its preset: it keeps the quest category too (a tester, 2026-10-15).
		uintptr_t here = 0;
		uint32_t from = 0;
		if (Peek(roomEx + ExtendedLevel, here) && here) (void)Peek(here + LevelId, from);
		if (EntityRadar::QuestWay(from, levelId) && TowerQuestRunning()) entity.category = EntityRadar::Category::Quest;
	}
	if (entity.name.empty()) entity.name = Strings::Current().exitUnnamed;
	TombSymbols::Mark(entity, Strings::Current());
	LogWarp(entity, warpId, row);
	return true;
}
void AddDistantExits(uintptr_t room, const Tables& tables, std::vector<EntityRadar::Entity>& entities) {
	std::vector<NativeLevelExits::Exit> exits;
	if (NativeLevelExits::Read(room, exits)) for (const auto& exit : exits) {
		EntityRadar::Entity entity{exit.warp + 1, EntityRadar::Kind::Exit, exit.position,
			LevelText(tables, exit.destination, LevelWarpKey), NativeLevelExits::Identity(exit.position),
			false, EntityRadar::Category::Exit, exit.destination};
		entity.nameKey = LevelKey(tables, exit.destination, LevelWarpKey);
		if (entity.name.empty()) entity.name = Strings::Current().exitUnnamed;
		if (EntityRadar::QuestWay(exit.source, exit.destination) && TowerQuestRunning()) entity.category = EntityRadar::Category::Quest;
		TombSymbols::Mark(entity, Strings::Current());
		if (std::none_of(entities.begin(), entities.end(), [&](const auto& existing) { return EntityRadar::SameTarget(existing, entity); }))
			entities.push_back(std::move(entity));
	}
}
void AddLevelBearings(uintptr_t room, const Tables& tables, std::vector<EntityRadar::Entity>& entities) {
	std::vector<NativeLevelAreas::Area> areas;
	const uintptr_t levelStruct = RoomLevel(room);
	uint32_t here = 0;
	if (NativeDrlg::Available() && levelStruct && Peek(levelStruct + LevelId, here)
		&& NativeLevelAreas::Read(room, areas)) {
		for (const auto& crossing : LevelAreas::Neighbours(areas, here)) {
			EntityRadar::Entity entity{crossing.level, EntityRadar::Kind::Exit, crossing.position,
				LevelText(tables, crossing.level, LevelNameKey), NativeLevelExits::Identity(crossing.position),
				false, EntityRadar::Category::Exit, crossing.level};
			entity.nameKey = LevelKey(tables, crossing.level, LevelNameKey);
			if (entity.name.empty()) entity.name = Strings::Current().exitUnnamed;
			if (std::none_of(entities.begin(), entities.end(), [&](const auto& existing) { return EntityRadar::SameTarget(existing, entity); }))
				entities.push_back(std::move(entity));
		}
	}
}
}
