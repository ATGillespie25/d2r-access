#include "native_entities.h"
#include "native_entities_players.h"
#include "native_entities_reads.h"
#include "native_entities_support.h"
#include "entity_layout.h"
#include "localization.h"
#include "native_ground_items.h"
#include "native_memory.h"
#include "speech_strings.h"
#include "ui_text.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <unordered_set>
#include <utility>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitType, GroundItemLayout::UnitId, GroundItemLayout::UnitMode,
	GroundItemLayout::UnitData, GroundItemLayout::UnitPath, GroundItemLayout::UnitNext,
	GroundItemLayout::RoomNeighbors, GroundItemLayout::RoomNeighborCount, GroundItemLayout::RoomFirstUnit,
	GroundItemLayout::MaxRooms, GroundItemLayout::MaxUnits;
using NativeMemory::Peek;
// The local player's party id, NoParty when alone or unreadable.
uint16_t LocalParty(uintptr_t head, uint32_t playerId) {
	uintptr_t entry = head;
	for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
		uint32_t id = 0;
		uint16_t party = NoParty;
		if (!Peek(entry + RosterUnitId, id)) return NoParty;
		if (id == playerId) return Peek(entry + RosterParty, party) ? party : NoParty;
		if (!Peek(entry + RosterNext, entry)) return NoParty;
	}
	return NoParty;
}
}

bool ReadPlayerCorpse(uintptr_t unit, uintptr_t room, uint32_t playerId, bool names, EntityRadar::Entity& entity) {
	uint32_t mode = 0, owner = 0, magic = 0;
	uintptr_t inventory = 0, data = 0;
	if (!Peek(unit + UnitMode, mode) || mode != PlayerCorpseMode
		|| !Peek(unit + UnitId, entity.id) || !entity.id || entity.id == playerId
		|| !InventoryOf(unit, inventory)) return false;
	if (!inventory || !Peek(inventory, magic) || magic != InventoryMagic
		|| !Peek(inventory + InventoryLinkId, owner) || !owner || owner == entity.id
		|| !DynamicPosition(unit, room, entity.position)) return false;
	entity.kind = EntityRadar::Kind::Corpse;
	entity.category = EntityRadar::Category::Corpse;
	entity.ownCorpse = owner == playerId;
	const auto& strings = Strings::Current();
	if (entity.ownCorpse) entity.name = strings.corpseOwn;
	// The game labels a corpse with the name in its own PlayerData (0xCE8F0 via 0x134FC0).
	else if (names && Peek(unit + UnitData, data) && data) {
		const auto name = UiText::Clean(CString(data + PlayerName, PlayerNameBytes));
		char text[128]{};
		if (!name.empty()) std::snprintf(text, sizeof text, strings.corpseOf, name.c_str());
		entity.name = text;
	}
	if (entity.name.empty()) entity.name = UiText::Clean(Localization::Text(PlayerCorpseNameKey));
	return !entity.name.empty();
}
bool ReadOtherPlayer(uintptr_t unit, uintptr_t room, uint32_t playerId, EntityRadar::Entity& entity) {
	uint32_t mode = 0, flags = 0;
	uintptr_t data = 0;
	if (!Peek(unit + UnitMode, mode) || mode == PlayerDeathMode || mode == PlayerCorpseMode
		|| !Peek(unit + UnitFlags1, flags) || (flags & ForcedDead)
		|| !Peek(unit + UnitId, entity.id) || !entity.id || entity.id == playerId
		|| !Peek(unit + UnitData, data) || !data || !DynamicPosition(unit, room, entity.position)) return false;
	entity.name = UiText::Clean(CString(data + PlayerName, PlayerNameBytes));
	entity.kind = EntityRadar::Kind::Player;
	entity.category = EntityRadar::Category::Player;
	return !entity.name.empty();
}
void ReadRoster(uintptr_t head, uint32_t playerId, uint32_t level, const std::vector<uint32_t>& loaded,
	std::vector<EntityRadar::Entity>& entities) {
	const uint16_t party = LocalParty(head, playerId);
	if (party == NoParty || !level) return;
	uintptr_t entry = head;
	for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
		EntityRadar::Entity entity;
		uint16_t memberParty = NoParty;
		uint32_t memberLevel = 0;
		int32_t x = 0, y = 0;
		if (Peek(entry + RosterUnitId, entity.id) && entity.id && entity.id != playerId
			&& std::find(loaded.begin(), loaded.end(), entity.id) == loaded.end()
			&& Peek(entry + RosterParty, memberParty) && memberParty == party
			&& Peek(entry + RosterLevel, memberLevel) && memberLevel == level
			&& Peek(entry + RosterX, x) && Peek(entry + RosterY, y)
			&& x > 0 && y > 0 && x <= UINT16_MAX && y <= UINT16_MAX) {
			entity.name = UiText::Clean(CString(entry + RosterName, PlayerNameBytes));
			entity.kind = EntityRadar::Kind::Player;
			entity.category = EntityRadar::Category::Player;
			entity.position = {static_cast<double>(x), static_cast<double>(y)};
			if (!entity.name.empty()) entities.push_back(std::move(entity));
		}
		if (!Peek(entry + RosterNext, entry)) return;
	}
}
bool OthersInGame(uintptr_t head, uint32_t playerId) {
	uintptr_t entry = head;
	for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
		uint32_t id = 0;
		if (!Peek(entry + RosterUnitId, id)) return false;
		if (id && id != playerId) return true;
		if (!Peek(entry + RosterNext, entry)) return false;
	}
	return false;
}
void ReadLoadedPlayers(std::vector<uintptr_t> rooms, size_t ring, uintptr_t level, uint32_t playerId,
	std::vector<uint32_t>& loaded, std::vector<EntityRadar::Entity>& entities) {
	std::unordered_set<uintptr_t> units;
	for (size_t i = 0; i < rooms.size(); ++i) {
		uintptr_t neighbors = 0, unit = 0;
		uint32_t count = 0;
		std::array<uintptr_t, MaxRooms> adjacent{};
		if (Peek(rooms[i] + RoomNeighbors, neighbors) && Peek(rooms[i] + RoomNeighborCount, count) && count <= MaxRooms
			&& (!count || NativeMemory::Copy(neighbors, adjacent.data(), count * sizeof(uintptr_t))))
			for (size_t n = 0; n < count && rooms.size() < MaxLoadedRooms; ++n)
				if (adjacent[n] && (!level || RoomLevel(adjacent[n]) == level)
					&& std::find(rooms.begin(), rooms.end(), adjacent[n]) == rooms.end()) rooms.push_back(adjacent[n]);
		if (i < ring || !Peek(rooms[i] + RoomFirstUnit, unit)) continue; // the ring's units are already read
		while (unit && units.size() < MaxUnits && units.insert(unit).second) {
			uint32_t type = 0, id = 0;
			if (!Peek(unit + UnitType, type)) break;
			if (type == GroundItemLayout::PlayerType && Peek(unit + UnitId, id) && id != playerId
				&& std::find(loaded.begin(), loaded.end(), id) == loaded.end()) {
				loaded.push_back(id);
				EntityRadar::Entity entity;
				if (ReadOtherPlayer(unit, rooms[i], playerId, entity)) entities.push_back(std::move(entity));
			}
			if (!Peek(unit + UnitNext, unit)) break;
		}
	}
}
std::string PortalOwner(uintptr_t data, uint32_t portalId) {
	uintptr_t entry = 0;
	if (!Verified().portalOwners) return {};
	if (Verified().roster && Peek(Verified().base + RosterHead, entry))
		for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
			uint32_t local = 0, remote = 0;
			if (!Peek(entry + RosterPortal, local) || !Peek(entry + RosterRemotePortal, remote)) break;
			if (local == portalId || remote == portalId) return UiText::Clean(CString(entry + RosterName, PlayerNameBytes));
			if (!Peek(entry + RosterNext, entry)) break;
		}
	return UiText::Clean(CString(data + ObjPortalOwner, PlayerNameBytes));
}

bool ReadRosterCorpses(uintptr_t head, uint32_t playerId, std::vector<CorpseMemory::Owner>& owners) {
	const NativeMemory::ReadScope scope;
	owners.clear();
	const uint16_t party = LocalParty(head, playerId);
	uintptr_t entry = head;
	for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
		CorpseMemory::Owner owner;
		uint16_t memberParty = NoParty;
		int32_t x = 0, y = 0;
		uintptr_t node = 0;
		if (!Peek(entry + RosterUnitId, owner.id) || !Peek(entry + RosterParty, memberParty) || !Peek(entry + RosterLevel, owner.level)
			|| !Peek(entry + RosterX, x) || !Peek(entry + RosterY, y) || !Peek(entry + RosterLife, owner.life)
			|| !Peek(entry + RosterCorpses, node)) return false;
		owner.name = UiText::Clean(CString(entry + RosterName, PlayerNameBytes));
		owner.partyMember = party != NoParty && memberParty == party && owner.id != playerId;
		owner.located = x > 0 && y > 0 && x <= UINT16_MAX && y <= UINT16_MAX;
		owner.position = {static_cast<double>(x), static_cast<double>(y)};
		for (size_t n = 0; node && n < MaxRosterCorpses; ++n) {
			uint32_t id = 0;
			if (!Peek(node + CorpseNodeId, id) || !Peek(node + CorpseNodeNext, node)) return false;
			if (id) owner.corpses.push_back(id);
		}
		owners.push_back(std::move(owner));
		if (!Peek(entry + RosterNext, entry)) return false;
	}
	return true;
}
bool ReadPlayersHere(uintptr_t player, uint32_t playerId, int level, std::vector<EntityRadar::Entity>& players) {
	const NativeMemory::ReadScope scope;
	players.clear();
	uint32_t type = 0, id = 0, levelId = 0;
	uintptr_t path = 0, room = 0;
	if (!player || !Peek(player + UnitType, type) || type != GroundItemLayout::PlayerType || !Peek(player + UnitId, id) || id != playerId
		|| !Peek(player + UnitPath, path) || !path || !Peek(path + PathRoom, room) || !room) return false;
	const uintptr_t structure = RoomLevel(room);
	if (!structure || !Peek(structure + LevelId, levelId) || levelId != static_cast<uint32_t>(level)) return false;
	std::vector<uint32_t> loaded;
	ReadLoadedPlayers({room}, 0, structure, playerId, loaded, players);
	return true;
}
bool ReadPlayersHere(uint32_t playerId, int level, std::vector<EntityRadar::Entity>& players) {
	uintptr_t player = 0, tables = 0;
	players.clear();
	return Verified().base && Verified().players && NativeGroundItems::RuntimeRoots(player, tables) && ReadPlayersHere(player, playerId, level, players);
}
bool ReadRosterPortals(uintptr_t head, std::vector<EntityRadar::RosterPortals>& roster) {
	const NativeMemory::ReadScope scope;
	roster.clear();
	uintptr_t entry = head;
	for (size_t i = 0; entry && i < MaxRosterEntries; ++i) {
		EntityRadar::RosterPortals member;
		if (Peek(entry + RosterPortal, member.local) && Peek(entry + RosterRemotePortal, member.remote)) {
			member.owner = UiText::Clean(CString(entry + RosterName, PlayerNameBytes));
			if (!member.owner.empty()) roster.push_back(std::move(member));
		}
		if (!Peek(entry + RosterNext, entry)) break;
	}
	return !roster.empty();
}
bool ReadRosterPortals(std::vector<EntityRadar::RosterPortals>& roster) {
	uintptr_t head = 0;
	roster.clear();
	return Verified().base && Verified().portalOwners && Verified().roster && Peek(Verified().base + RosterHead, head) && head && ReadRosterPortals(head, roster);
}
bool ReadRosterCorpses(uint32_t playerId, std::vector<CorpseMemory::Owner>& owners) {
	uintptr_t head = 0;
	owners.clear();
	return Verified().base && Verified().rosterCorpses && Peek(Verified().base + RosterHead, head) && head && ReadRosterCorpses(head, playerId, owners);
}
}
