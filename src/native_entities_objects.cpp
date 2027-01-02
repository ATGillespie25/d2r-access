#include "native_entities.h"
#include "native_entities_exits.h"
#include "native_entities_objects.h"
#include "native_entities_players.h"
#include "native_entities_support.h"
#include "cairn_stones.h"
#include "entity_layout.h"
#include "generated/lootables.h"
#include "localization.h"
#include "native_ground_items.h"
#include "native_level_exits.h"
#include "native_memory.h"
#include "quest_seals.h"
#include "speech_strings.h"
#include "ui_text.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitClass, GroundItemLayout::UnitId, GroundItemLayout::UnitMode, GroundItemLayout::UnitData,
	GroundItemLayout::MaxTableRows;
using NativeMemory::Peek;
// What the object is for, from the table row the caller has already read.
// Order matters: a waypoint and a portal are both exits, but a player asking
// for a waypoint does not want the town portal, so the specific categories
// are tested before the general one.
EntityModel::Category ObjectCategory(uint32_t classId, uint8_t subClass, bool openWarp, const std::string& key) {
	if (subClass & SubClassWaypoint) return EntityModel::Category::Waypoint;
	if ((subClass & (SubClassPortal | SubClassGate)) || Generated::PortalArtObject(classId)) return EntityModel::Category::Portal;
	// Wells and obelisks restore or alter the player the way shrines do, and a
	// player looking for "a shrine" means any of them.
	if (subClass & (SubClassShrine | SubClassWell | SubClassObelisk)) return EntityModel::Category::Shrine;
	// Everything that gives the player loot, from the game's own objects.txt
	// by way of src/generated/lootables.h. The SubClass container bit is NOT
	// that set and never was: every Act 1 rogue corpse has SubClass 0, and so
	// do Barrel, Urn2, Casket3, Chest4 and Act3DungeonCasket, while Act 2/3
	// corpses carry it -- so the dead rogue a player loots in the Blood Moor
	// was filed beside levers and doors, and some chests were not treasure at
	// all. OperateFn is the real signal; the generated header lists its whole
	// membership. The bit still counts, so a row the generator has not seen
	// classifies exactly as it did before.
	if (Generated::LootableObject(classId) || (subClass & SubClassContainer)) return EntityModel::Category::Treasure;
	if (openWarp) return EntityModel::Category::Exit;
	if (key == BankNameKey) return EntityModel::Category::Stash;
	// Levers, statues and doors carry no SubClass bit of their own.
	return EntityModel::Category::Interactable;
}

// A world object the player opens for loot. The game's own interaction handler
// says which ones (objects.txt OperateFn), together with the shape every
// container shares: the game lets it be clicked while it is shut and not once
// it is open — which is also why an opened one stops being read at all, two
// lines below. Handler values, and the proof that each offset here equals its
// objects.txt column on all 587 rows: tools/objects_containers.py.
bool IsContainer(uintptr_t row) {
	uint8_t operate = 0, shut = 0, opened = 0;
	if (!Peek(row + ObjOperateFn, operate) || !Peek(row + ObjSelectable + ObjectNeutral, shut)
		|| !Peek(row + ObjSelectable + ObjectOpened, opened) || !shut || opened) return false;
	return std::find(ContainerOperateFns.begin(), ContainerOperateFns.end(), operate) != ContainerOperateFns.end();
}
// The game gives all five seals one label; the number tells them apart.
std::string SealName(const std::string& label, uint8_t seal) {
	char text[512]{};
	std::snprintf(text, sizeof text, Strings::Current().sealNumbered, label.c_str(), static_cast<int>(seal));
	return text;
}
}

bool ReadObject(uintptr_t unit, uintptr_t room, const Tables& tables, uint64_t session, EntityModel::Entity& entity) {
	uint32_t mode = 0, classId = 0;
	if (!Peek(unit + UnitMode, mode) || mode >= ObjectModeCount || !Peek(unit + UnitClass, classId) || classId >= tables.objectCount
		|| !Peek(unit + UnitId, entity.id) || !StaticPosition(unit, room, entity.position)) return false;
	const uintptr_t row = tables.objects + classId * ObjectStride;
	// A seal is counted in every mode: the open ones are what the count is made of.
	const uint8_t seal = Generated::SealOrdinal(classId);
	if (seal && mode != ObjectNeutral)
		QuestSeals::ObserveOpened(session, {seal, entity.position, SealName(UiText::Clean(Localization::Text(CString(row + ObjNameKey, MaxKeyBytes))), seal)});
	else if (seal) QuestSeals::Observe(session, seal, false);
	if (classId == RogueFountainClass) {
		entity.kind = EntityModel::Kind::Object;
		entity.category = EntityModel::Category::Interactable;
		entity.placeId = NativeLevelExits::Identity(entity.position);
		entity.name = Strings::Current().rogueFountain;
		entity.mapLandmark = true;
		return true;
	}
	uint8_t selectable = 0, door = 0, subClass = 0, openWarp = 0, operate = 0;
	// Only what the game itself lets the player target in the object's current mode.
	if (!Peek(row + ObjSelectable + mode, selectable) || !selectable || !Peek(row + ObjIsDoor, door)
		|| !Peek(row + ObjSubClass, subClass) || !Peek(row + ObjOpenWarp, openWarp)
		|| !Peek(row + ObjOperateFn, operate)) return false;
	if (operate == WellOperateFn) subClass |= SubClassWell;
	uint8_t collision = 0;
	uint32_t width = 0, height = 0;
	// Doors use their separate DOOR collision bit; retain their existing sight policy.
	if (!door && Peek(row + ObjHasCollision + mode, collision) && collision
		&& Peek(row + ObjSizeX, width) && Peek(row + ObjSizeY, height)
		&& width > 0 && height > 0 && width <= UINT16_MAX && height <= UINT16_MAX)
		entity.footprint = {width, height};
	entity.container = IsContainer(row);
	entity.corpse = entity.container && Generated::CorpseObject(classId);
	entity.weaponRack = entity.container && Generated::WeaponRackObject(classId);
	entity.well = (subClass & SubClassWell) != 0;
	entity.unreadTome = mode == ObjectNeutral && Generated::TomeObject(classId);
	if (door && mode == ObjectNeutral) entity.shutDoor = Generated::DoorOpenSound(classId);
	else if (door) entity.openedDoor = Generated::DoorOpenSound(classId);
	entity.openDoor = door && mode != ObjectNeutral;
	if (Peek(row + ObjSizeX, width) && Peek(row + ObjSizeY, height) && width <= UINT16_MAX && height <= UINT16_MAX) {
		entity.size = {static_cast<int>(width), static_cast<int>(height)};
		if (door && mode == ObjectNeutral) entity.doorSpan = std::max(width, height);
	}
	entity.questObject = Generated::QuestItemObject(classId) || Generated::QuestMechanismStep(classId, mode);
	if (operate == TeleportPadOperateFn) entity.padClass = static_cast<uint16_t>(classId);
	entity.secretDoor = operate == SecretDoorOperateFn && mode == ObjectNeutral;
	if (CairnStones::Index(classId) && operate == CairnStoneOperateFn) {
		entity.cairnStone = static_cast<uint8_t>(*CairnStones::Index(classId) + 1);
		entity.questObject = mode == ObjectNeutral;
	}
	const auto key = CString(row + ObjNameKey, MaxKeyBytes);
	// Objects that take the player to another area: portals, gates and waypoints by
	// SubClass, the OpenWarp stairs/trapdoors and the sewer stairs, and objects named after a level
	// (Duriel's portal, the Ancients' gateway) whose key is a Levels key.
	// The sewer stairs are the way through themselves, with no OpenWarp flag (RoomWarpOperateFn).
	const bool warp = openWarp || operate == RoomWarpOperateFn;
	// Listed with the exits too: Tal Rasha's Chamber behind the tomb's broken wall (a tester, 2026-10-24).
	const bool namedExit = tables.levelKeys && tables.levelKeys->contains(key);
	// Drawn as a portal and named after no level: the way out after Baal, to the closing cinematic.
	const bool exit = (subClass & SubClassExit) || warp || namedExit || Generated::PortalArtObject(classId);
	entity.kind = exit ? EntityModel::Kind::Exit : EntityModel::Kind::Object;
	entity.category = ObjectCategory(classId, subClass, warp || namedExit, key);
	if (namedExit) entity.destinationLevel = LevelNamed(tables, key);
	if (EntityModel::QuestSource(entity)) entity.category = EntityModel::Category::Quest;
	// Stairs, waypoints and the stash stand where the level's layout put them.
	if (openWarp || namedExit || entity.category == EntityModel::Category::Waypoint || entity.category == EntityModel::Category::Stash)
		entity.placeId = NativeLevelExits::Identity(entity.position);
	uintptr_t data = 0;
	if (door) entity.name = UiText::Clean(Localization::Text(mode == ObjectOpened ? DoorOpenText : DoorClosedText));
	if (subClass & SubClassShrine) {
		uintptr_t record = 0;
		uint16_t nameId = 0;
		if (Peek(unit + UnitData, data) && data && Peek(data + ObjLinkRecord, record) && record && Peek(record + ShrineNameId, nameId) && nameId)
			entity.name = UiText::Clean(Localization::Text(nameId));
	}
	if (subClass & SubClassPortal) { // the game labels a portal with its destination level
		uint8_t low = 0, high = 0;
		if (Peek(unit + UnitData, data) && data && Peek(data + ObjPortalLevel, low)
			&& (!Verified().widePortalLevel || Peek(data + ObjPortalLevelHigh, high))) {
			const uint32_t levelId = low | static_cast<uint32_t>(high) << 8;
			entity.name = LevelText(tables, levelId, LevelNameKey);
			entity.nameKey = LevelKey(tables, levelId, LevelNameKey);
			entity.destinationLevel = levelId;
			entity.owner = PortalOwner(data, entity.id);
			// A player's portal is listed by its owner alone; where it leads is read on reaching it,
			// so one opened anew is never listed twice under two names (a tester, 2026-10-22).
			if (const auto& owner = entity.owner; !owner.empty()) {
				char text[512]{};
				std::snprintf(text, sizeof text, Strings::Current().portalOwned, owner.c_str());
				entity.name = text;
				entity.nameKey.clear(); // composed
			}
		}
		// Its objects.txt key is "Portal to ", a prefix: no name without the level.
		if (entity.name.empty()) entity.name = Strings::Current().exitUnnamed;
	}
	// Unfolded or opened, stairs and trapdoors are named after where they lead, as a warp is: each
	// Kurast temple its own instead of "Stairs" (a tester, 2026-10-26).
	if (openWarp && mode == ObjectOpened) {
		if (const uint32_t levelId = OpenedWarpDestination(room)) {
			entity.name = LevelText(tables, levelId, LevelWarpKey);
			entity.nameKey = LevelKey(tables, levelId, LevelWarpKey);
			entity.destinationLevel = levelId;
		}
		LogUnfolded(entity, classId);
	}
	if (entity.name.empty() && !key.empty()) {
		entity.name = UiText::Clean(Localization::Text(key));
		entity.nameKey = key;
	}
	// The glowing quest and reward chests, told from the plain ones (a tester, 2026-10-17).
	if (Generated::RadiantObject(classId) && !entity.name.empty()) {
		char text[256]{};
		std::snprintf(text, sizeof text, Strings::Current().radiantObject, entity.name.c_str());
		entity.name = text;
		entity.nameKey.clear(); // composed
	}
	// Spatial cues are derived from the object row, not its translated label.
	// Keep those cues alive while string tables are unavailable or reloading.
	if (entity.name.empty() && entity.kind == EntityModel::Kind::Exit) entity.name = Strings::Current().exitUnnamed;
	if (entity.name.empty() && (entity.container || entity.questObject || entity.cairnStone)) entity.name = Strings::Current().containerUnnamed;
	if (entity.cairnStone) {
		entity.worldName = entity.name;
		entity.nameKey.clear(); // the spoken name is composed below
		const auto& strings = Strings::Current();
		char text[512]{};
		std::snprintf(text, sizeof text, strings.cairnStoneSymbol, entity.worldName.c_str(),
			strings.cairnSymbols[entity.cairnStone - 1]);
		entity.name = text;
	}
	if (seal) { // the game gives all five one label
		entity.seal = seal;
		entity.worldName = entity.name;
		entity.nameKey.clear();
		entity.name = SealName(entity.worldName, seal);
	}
	return !entity.name.empty();
}

bool CountContainerRowsAt(uintptr_t tablesAddress, size_t& rows, size_t& total) {
	uintptr_t objects = 0;
	uint64_t count = 0;
	if (!tablesAddress || !Peek(tablesAddress + Objects, objects) || !objects
		|| !Peek(tablesAddress + ObjectCount, count) || count > MaxTableRows) return false;
	rows = 0;
	total = static_cast<size_t>(count);
	for (size_t row = 0; row < total; ++row) rows += IsContainer(objects + row * ObjectStride);
	return true;
}

bool CountContainerRows(size_t& rows, size_t& total) {
	uintptr_t player = 0, tables = 0;
	if (!Verified().base || !NativeGroundItems::RuntimeRoots(player, tables)) return false;
	return CountContainerRowsAt(tables, rows, total);
}
}
