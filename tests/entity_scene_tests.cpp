// What the native reader makes of two whole scenes, pinned entry by entry: which things are listed, in what
// order, under which names, kinds and ids. Built over synthetic memory with every optional part of the reader on.
#include "native_entities.h"

#include "entity_layout.h"
#include "generated/lootables.h"
#include "ground_item_layout.h"
#include "level_exit_layout.h"
#include "localization.h"
#include "native_drlg.h"
#include "native_entities_support.h"
#include "native_level_areas.h"
#include "native_preset_map.h"
#include "native_quest_flags.h"
#include "quest_seals.h"
#include "speech_strings.h"
#include "test_support.h"
#include "town_npcs.h"

#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace D2RAccess {
namespace {
constexpr uint32_t PlaceholderNameId = 5382, ChampionFormat = 11072, ChampionWord = 3220, FireEnchanted = 700, FanaticWord = 701;
// The resistances and pierces the scene's UNIT_GetStat answers.
std::map<std::pair<uintptr_t, int>, int> stats;
int __fastcall FakeStat(uintptr_t unit, int stat, uint32_t) {
	const auto found = stats.find({unit, stat});
	return found == stats.end() ? 0 : found->second;
}
// What the parts outside this reader answer.
std::vector<NativePets::Pet> pets;
uintptr_t ownedUnit = 0;
std::vector<NativePresetMap::Map> maps;
std::vector<NativeLevelAreas::Area> areas;
std::map<int, uint16_t> questFlags;
}
// Every text is its own id or key, so an entry shows where its name came from.
namespace Localization {
std::string Text(uint32_t id) {
	if (id == PlaceholderNameId) return "an evil force";
	if (id == ChampionFormat) return "%0 %1";
	return "#" + std::to_string(id);
}
std::string Text(std::string_view key) {
	if (key == EntityLayout::PlaceholderNameKey) return "an evil force";
	return "<" + std::string(key) + ">";
}
}
namespace NativePets {
bool Initialize(const D2RL::PluginContext*) { return true; }
std::optional<std::vector<Pet>> All() { return pets; }
bool PlayerOwned(uintptr_t unit) { return ownedUnit && unit == ownedUnit; }
}
namespace NativePresetMap {
bool ReadLevel(uintptr_t, std::vector<Map>& output) { output = maps; return true; }
}
namespace NativeDrlg {
bool Available() { return true; }
}
namespace NativeLevelAreas {
bool Read(uintptr_t, std::vector<Area>& output) { output = areas; return true; }
}
namespace NativeQuestFlags {
std::optional<uint16_t> Read(int quest) {
	const auto found = questFlags.find(quest);
	return found == questFlags.end() ? std::nullopt : std::optional(found->second);
}
}
}

using namespace D2RAccess;
using namespace EntityLayout;
namespace G = D2RAccess::GroundItemLayout;
namespace {
constexpr uint32_t Me = 42;
constexpr size_t UnitBytes = 0x200, PathBytes = 0x100, LevelRows = 140, MonsterRows = 530, ObjectRows = 590;

struct Block {
	explicit Block(size_t size) : bytes(size) {}
	std::vector<uint8_t> bytes;
	uintptr_t Address() const { return reinterpret_cast<uintptr_t>(bytes.data()); }
	template<class T> Block& At(size_t offset, T value) { std::memcpy(bytes.data() + offset, &value, sizeof(value)); return *this; }
	Block& Text(size_t offset, const char* text) { std::memcpy(bytes.data() + offset, text, std::strlen(text) + 1); return *this; }
};

// The two places the reader looks at in the game's image: the roster's head and UNIT_GetStat.
uintptr_t Image() {
	static const uintptr_t base = [] {
		constexpr size_t Page = 0x1000;
		auto* const image = static_cast<uint8_t*>(VirtualAlloc(nullptr, RosterHead + Page, MEM_RESERVE, PAGE_NOACCESS));
		Check(image != nullptr, "the image is reserved");
		Check(VirtualAlloc(image + RosterHead, sizeof(uintptr_t), MEM_COMMIT, PAGE_READWRITE) != nullptr, "the roster's page is there");
		uint8_t* const code = image + EntityLayout::GetStat;
		Check(VirtualAlloc(code, 16, MEM_COMMIT, PAGE_EXECUTE_READWRITE) != nullptr, "UNIT_GetStat's page is there");
		const auto target = reinterpret_cast<uintptr_t>(&FakeStat);
		const uint8_t jump[] = {0xFF, 0x25, 0, 0, 0, 0}; // jmp [rip+0]
		std::memcpy(code, jump, sizeof(jump));
		std::memcpy(code + sizeof(jump), &target, sizeof(target));
		return reinterpret_cast<uintptr_t>(image);
	}();
	return base;
}

struct Scene {
	std::vector<std::unique_ptr<Block>> blocks;
	Block &tables, &monsters, &objects, &levels, &monsters2, &udead;
	Block& player;
	Scene() : tables(Make(0x1600)), monsters(Make(MonStatStride * MonsterRows)), objects(Make(ObjectStride * ObjectRows)),
		levels(Make(LevelStride * LevelRows)), monsters2(Make(MonStats2Stride * 4)), udead(Make(32)), player(Make(UnitBytes)) {
		tables.At(MonStats, monsters.Address()).At<uint64_t>(MonStatCount, MonsterRows);
		tables.At(Objects, objects.Address()).At<uint64_t>(ObjectCount, ObjectRows);
		tables.At(Levels, levels.Address()).At<uint64_t>(LevelCount, LevelRows);
		tables.At(MonStats2, monsters2.Address()).At<uint64_t>(MonStats2Count, 4);
		tables.At(UdeadStateMask, udead.Address()).At<uint64_t>(StateCount, 232);
		udead.At<uint32_t>(0, 1u << 5); // state 5 marks a used corpse
		monsters2.At<uint8_t>(MonStats2Stride + MonStats2Flags, CorpseSelectable); // row 1 can be taken
		for (size_t row = 1; row < LevelRows; ++row) {
			levels.Text(row * LevelStride + LevelNameKey, ("L" + std::to_string(row)).c_str());
			levels.Text(row * LevelStride + LevelWarpKey, ("To L" + std::to_string(row)).c_str());
		}
	}
	Block& Make(size_t size) { return *blocks.emplace_back(std::make_unique<Block>(size)); }

	// ---- rooms ----
	struct Room { Block *active, *logical; Block* lastUnit = nullptr; Block* lastPreset = nullptr; Block* lastWarp = nullptr; };
	Room MakeRoom(Block& level, int tileX, int tileY) {
		using namespace LevelExitLayout;
		Room room{&Make(0xC0), &Make(0x100)};
		room.active->At(RoomExtended, room.logical->Address());
		room.logical->At(ExtendedLevel, level.Address());
		room.logical->At<int>(RoomTileX, tileX).At<int>(RoomTileY, tileY).At<int>(RoomTileWidth, 8).At<int>(RoomTileHeight, 8);
		return room;
	}
	Block& Level(uint32_t id) { return Make(0x200).At(LevelId, id); }
	void Neighbours(Room& room, const std::vector<const Room*>& others) {
		Block& list = Make(others.size() * sizeof(uintptr_t));
		for (size_t i = 0; i < others.size(); ++i) list.At(i * sizeof(uintptr_t), others[i]->active->Address());
		room.active->At(G::RoomNeighbors, list.Address()).At(G::RoomNeighborCount, static_cast<uint32_t>(others.size()));
	}
	void Preset(Room& room, uint32_t type, uint32_t row, int x, int y) {
		using namespace LevelExitLayout;
		Block& preset = Make(0x30).At(PresetType, type).At(PresetClass, row).At(PresetX, x).At(PresetY, y);
		if (room.lastPreset) room.lastPreset->At(PresetNext, preset.Address());
		else room.logical->At(RoomPresets, preset.Address());
		room.lastPreset = &preset;
	}
	void WarpNode(Room& room, uint32_t id, uint32_t destination, bool noInteract) {
		Block& target = Make(0x100).At(ExtendedLevel, Level(destination).Address());
		Block& row = Make(0x60).At(LvlWarpId, id).At<uint32_t>(LvlWarpNoInteract, noInteract);
		Block& node = Make(0x40).At(WarpNodeDestination, target.Address()).At<int32_t>(WarpNodeActive, 1).At(WarpNodeRow, row.Address());
		if (room.lastWarp) room.lastWarp->At(WarpNodeNext, node.Address());
		else room.logical->At(RoomWarpNodes, node.Address());
		room.lastWarp = &node;
	}

	// ---- units ----
	Block& Add(Room& room, Block& unit, uint32_t type, uint32_t id, uint32_t row, uint32_t mode) {
		unit.At(G::UnitType, type).At(G::UnitId, id).At(G::UnitClass, row).At(G::UnitMode, mode);
		if (room.lastUnit) room.lastUnit->At(G::UnitNext, unit.Address());
		else room.active->At(G::RoomFirstUnit, unit.Address());
		room.lastUnit = &unit;
		return unit;
	}
	Block& Moving(Room& room, Block& unit, uint32_t type, uint32_t id, uint32_t row, uint32_t mode, uint32_t x, uint32_t y) {
		unit.At(G::UnitPath, Make(PathBytes).At(0, x << 16).At(4, y << 16).At(PathRoom, room.active->Address()).Address());
		return Add(room, unit, type, id, row, mode);
	}
	Block& Standing(Room& room, uint32_t type, uint32_t id, uint32_t row, uint32_t mode, int x, int y) {
		Block& unit = Make(UnitBytes);
		unit.At(G::UnitPath, Make(PathBytes).At(0, room.active->Address()).At(G::StaticX, x).At(G::StaticY, y).Address());
		return Add(room, unit, type, id, row, mode);
	}
	// A monster and its MonsterData, whose name parts are all absent as at its spawn.
	std::pair<Block&, Block&> Monster(Room& room, uint32_t id, uint32_t row, uint32_t mode, uint32_t x, uint32_t y) {
		Block& data = Make(PathBytes);
		for (size_t part = 0; part < MonNameParts; ++part) data.At<uint16_t>(MonNameIds + part * 2, NoText);
		Block& unit = Moving(room, Make(UnitBytes), MonsterType, id, row, mode, x, y);
		unit.At(G::UnitData, data.Address());
		return {unit, data};
	}
	Block& Person(Room& room, uint32_t id, const char* name, uint32_t mode, uint32_t x, uint32_t y) {
		return Moving(room, Make(UnitBytes), G::PlayerType, id, 0, mode, x, y).At(G::UnitData, Make(PathBytes).Text(PlayerName, name).Address());
	}
	void Corpse(Room& room, uint32_t id, const char* name, uint32_t owner, uint32_t x, uint32_t y) {
		Person(room, id, name, PlayerCorpseMode, x, y).At(UnitInventory, Make(0x60).At(0, InventoryMagic).At(InventoryLinkId, owner).Address());
	}

	// ---- table rows ----
	void Hostile(uint32_t row, uint16_t name, uint8_t flags = 0) {
		monsters.At<uint16_t>(row * MonStatStride + MonNameId, name).At<uint8_t>(row * MonStatStride + MonAlign, AlignHostile)
			.At<uint8_t>(row * MonStatStride + MonFlagsA, FlagKillable | flags).At<int16_t>(row * MonStatStride + MonStatsExtra, 1);
	}
	void Townsperson(uint32_t row, uint16_t name) {
		monsters.At<uint16_t>(row * MonStatStride + MonNameId, name).At<uint8_t>(row * MonStatStride + MonAlign, AlignFriendly)
			.At<uint8_t>(row * MonStatStride + MonFlagsA, FlagNpc | FlagInteract);
	}
	struct Thing { uint8_t operate = 0, subClass = 0; bool door = false, warp = false, opened = false; };
	void Object(uint32_t row, const char* key, Thing thing) {
		const size_t at = row * ObjectStride;
		objects.Text(at + ObjNameKey, key).At<uint8_t>(at + ObjOperateFn, thing.operate).At<uint8_t>(at + ObjSubClass, thing.subClass)
			.At<uint8_t>(at + ObjIsDoor, thing.door).At<uint8_t>(at + ObjOpenWarp, thing.warp)
			.At<uint8_t>(at + ObjSelectable + ObjectNeutral, 1).At<uint8_t>(at + ObjSelectable + ObjectOpened, thing.opened)
			.At<uint32_t>(at + ObjSizeX, 3).At<uint32_t>(at + ObjSizeY, 2).At<uint8_t>(at + ObjHasCollision + ObjectNeutral, 1);
	}

	struct Member { uint32_t id; uint16_t party; uint32_t level; int32_t x, y; const char* name; uint32_t portal; };
	uintptr_t Roster(const std::vector<Member>& members) {
		uintptr_t next = 0;
		for (size_t i = members.size(); i-- > 0;) {
			const auto& member = members[i];
			Block& entry = Make(RosterNext + 8);
			entry.Text(RosterName, member.name).At(RosterUnitId, member.id).At(RosterParty, member.party).At(RosterLevel, member.level)
				.At(RosterX, member.x).At(RosterY, member.y).At(RosterPortal, member.portal).At(RosterNext, next);
			next = entry.Address();
		}
		std::memcpy(reinterpret_cast<void*>(Image() + RosterHead), &next, sizeof(next));
		return next;
	}
};

std::string Number(double value) {
	char text[32]{};
	std::snprintf(text, sizeof(text), "%.10g", value);
	return text;
}
// Every field an entry has set, so that a changed one cannot hide.
std::string Describe(const EntityModel::Entity& e) {
	std::string text = "id=" + std::to_string(e.id) + " kind=" + std::to_string(static_cast<int>(e.kind)) + " cat="
		+ std::to_string(static_cast<int>(e.category)) + " at=" + Number(e.position.x) + "," + Number(e.position.y) + " \"" + e.name + '"';
	const auto number = [&](const char* name, uint64_t value) { if (value) text += std::string(" ") + name + "=" + std::to_string(value); };
	const auto words = [&](const char* name, const std::string& value) { if (!value.empty()) text += std::string(" ") + name + "=\"" + value + '"'; };
	if (e.unit != EntityModel::Entity::NoUnit) text += " unit=" + std::to_string(e.unit);
	number("place", e.placeId); number("to", e.destinationLevel); words("key", e.nameKey); words("world", e.worldName); words("owner", e.owner);
	number("container", e.container); number("corpse", e.corpse); number("rack", e.weaponRack); number("quest", e.questObject);
	number("cairn", e.cairnStone); number("seal", e.seal); number("pad", e.padClass); number("well", e.well); number("tome", e.unreadTome);
	number("shut", static_cast<uint64_t>(e.shutDoor)); number("open", static_cast<uint64_t>(e.openedDoor)); number("span", e.doorSpan);
	number("width", e.footprint.width); number("height", e.footprint.height); number("alert", e.npcAlert); number("landmark", e.mapLandmark);
	number("doorway", e.doorway); number("secret", e.secretDoor); number("own", e.ownCorpse); number("immobile", e.immobile);
	number("questBoss", e.questBoss); number("filtered", e.filtered);
	number("important", e.enemy.important); number("resurrector", e.enemy.resurrector); number("ranged", e.enemy.ranged);
	number("boss", e.enemy.boss); number("flags", e.enemy.flags); words("rank", e.enemy.rank); words("nature", e.enemy.nature); words("details", e.enemy.details);
	for (const auto enchantment : e.enemy.enchantments) number("enchantment", enchantment);
	return text;
}
void Same(const std::vector<EntityModel::Entity>& entities, const std::vector<std::string>& expected, const char* what) {
	std::vector<std::string> found;
	for (const auto& entity : entities) found.push_back(Describe(entity));
	if (found != expected) {
		std::cerr << what << " reads:\n";
		for (const auto& line : found) std::cerr << "\t\tR\"(" << line << ")\",\n";
	}
	Check(found == expected, what);
}

// Every check of the game's code passed: the state the reader is in where all its parts work.
void AllVerified() {
	NativeEntities::Support all{.base = Image(), .plate = MonsterPlate::Tables{}, .immunities = true, .corpses = true, .rosterCorpses = true,
		.players = true, .roster = true, .sockets = true, .unbuilt = true, .npcAlerts = true, .usableCorpses = true, .portalOwners = true,
		.widePortalLevel = true};
	all.plate->enchantments[9] = FireEnchanted;
	all.plate->champions[0] = {36, FanaticWord};
	NativeEntities::Assume(all);
}

// The Black Marsh, with something of every kind around a Necromancer.
void Wilderness() {
	using namespace LevelExitLayout;
	constexpr uint64_t Session = 11;
	Scene s;
	Block& marsh = s.Level(6);
	auto here = s.MakeRoom(marsh, 20, 20), beside = s.MakeRoom(marsh, 28, 20), beyond = s.MakeRoom(marsh, 36, 20), unloaded = s.MakeRoom(marsh, 44, 20);
	auto foreign = s.MakeRoom(s.Level(7), 20, 28);
	marsh.At(LevelFirstRoom, here.logical->Address());
	here.logical->At(RoomNext, beside.logical->Address());
	beside.logical->At(RoomNext, beyond.logical->Address());
	beyond.logical->At(RoomNext, unloaded.logical->Address());
	s.Neighbours(here, {&beside, &here, &foreign});
	s.Neighbours(beside, {&here, &beyond});

	// Monsters.
	s.Moving(here, s.player, G::PlayerType, Me, NecromancerClass, 1, 110, 110);
	s.Hostile(1, 3013);
	s.Hostile(2, 3014, MonsterPlate::RowDemon);
	s.Hostile(45, 3045);
	s.Hostile(58, 3058);
	s.Hostile(149, 3149);
	s.Hostile(206, 3206);
	s.Hostile(229, 3229);
	s.Hostile(267, 3267);
	s.Hostile(497, 3497);
	s.monsters.At<uint8_t>(2 * MonStatStride + MonFlagsRanged, FlagRanged).At<uint8_t>(58 * MonStatStride + MonFlagsBoss, FlagBoss);
	s.Monster(here, 1, 1, 1, 111, 110);
	s.Hostile(3, PlaceholderNameId);
	s.Monster(here, 2, 3, 1, 111, 111);
	const auto [champion, championData] = s.Monster(here, 3, 2, 1, 112, 110);
	championData.At<uint16_t>(MonRarityFlags, MonsterPlate::FlagChampion).At<uint8_t>(MonEnchantments, 36).At<uint8_t>(MonEnchantments + 2, 9)
		.At<uint16_t>(MonNameIds, ChampionFormat).At<uint16_t>(MonNameIds + 2, ChampionWord).At<uint16_t>(MonNameIds + 4, 3014);
	stats[{champion.Address(), 39}] = 120;            // immune to fire
	stats[{champion.Address(), 43}] = 110;            // to cold, but for the player's pierce
	stats[{s.player.Address(), 187}] = 20;
	const auto [countess, countessData] = s.Monster(here, 4, 45, 1, 113, 112);
	countessData.At<uint16_t>(MonRarityFlags, MonSuperUnique).At(MonCachedName, s.Make(64).Text(0, "The Countess").Address());
	s.Monster(here, 5, 58, 1, 114, 110);
	s.Monster(here, 6, 497, 1, 115, 110);
	s.Monster(here, 7, 206, 1, 116, 110);
	s.Monster(here, 8, 149, 1, 117, 110);
	s.Monster(here, 9, 1, 1, 118, 110);               // a skeleton of the player's own
	pets = {{.id = 9, .owner = Me, .classId = 1, .type = 1}};
	ownedUnit = s.Monster(here, 10, 1, 1, 119, 110).first.Address();
	s.Monster(here, 11, 1, MonsterDead, 111, 114);    // a corpse the player can take
	s.Monster(here, 12, 1, MonsterDead, 112, 114).first.At(UnitStats,
		s.Make(StatsActiveStates + 32).At<int32_t>(StatsExtended, -1).At<uint32_t>(StatsActiveStates, 1u << 5).Address());
	s.Monster(here, 13, 1, MonsterDeath, 113, 114);
	s.Monster(here, 14, 229, MonsterDead, 114, 114).second.At<uint16_t>(MonRarityFlags, MonSuperUnique); // Radament, killed
	s.Townsperson(265, 2900);
	const auto [npc, npcData] = s.Monster(here, 15, 265, 1, 116, 112);
	npc.At(UnitGraphics, s.Make(GraphicsOverlays + 8).At(GraphicsOverlays, s.Make(OverlayNext + 8).At(OverlayId, NpcAlertOverlay).Address()).Address());

	// Players and their corpses.
	s.Person(here, 60, "Friend", 1, 105, 112);
	s.Person(here, 61, "Fallen", PlayerDeathMode, 105, 113);
	s.Corpse(here, 50, "Me", Me, 106, 112);
	s.Corpse(here, 51, "Fallen", 61, 105, 113);
	s.Person(beyond, 62, "Scout", 1, 190, 110);
	const std::vector<Scene::Member> party{{Me, 3, 6, 110, 110, "Me", 90}, {60, 3, 6, 500, 500, "Friend", 91}, {62, 3, 6, 500, 500, "Scout", 0},
		{63, 3, 6, 300, 310, "Far", 0}, {64, 3, 7, 300, 310, "Elsewhere", 0}, {65, NoParty, 6, 300, 310, "Stranger", 0}};
	const uintptr_t roster = s.Roster(party);

	// Objects, a dropped item among them, which another reader has.
	s.Standing(here, G::ItemUnitType, 200, 0, G::OnGround, 108, 108);
	const auto chest = ContainerOperateFns.front();
	s.Object(RogueFountainClass, "Fountain", {});
	s.Object(17, "StoneAlpha", {.operate = CairnStoneOperateFn, .opened = true});
	s.Object(8, "TowerTome", {.operate = 28});
	s.Object(5, "LargeChest", {.operate = chest});
	s.Object(54, "RogueCorpse", {.operate = chest});
	s.Object(106, "WeaponRack", {.operate = chest});
	s.Object(354, "GlowingChest", {.operate = chest});
	s.Object(26, "Gibbet", {});
	s.Object(294, "Door", {.door = true, .opened = true});
	s.Object(129, "Panel", {.operate = SecretDoorOperateFn});
	s.Object(192, "Pad", {.operate = TeleportPadOperateFn});
	s.Object(130, "Well", {.operate = WellOperateFn});
	s.Object(2, "Shrine", {.subClass = SubClassShrine});
	s.Object(59, "TownPortal", {.subClass = SubClassPortal, .opened = true});
	s.Object(60, "HellGate", {.subClass = SubClassGate});
	s.Object(119, "Waypoint", {.subClass = SubClassWaypoint});
	s.Object(267, BankNameKey, {});
	s.Object(100, "L73", {});
	s.Object(74, "Trapdoor", {.warp = true, .opened = true});
	s.Object(366, "SewerStairs", {.operate = RoomWarpOperateFn});
	s.Object(565, "LastPortal", {});
	s.Object(394, "Seal", {});
	s.Standing(here, ObjectType, 70, RogueFountainClass, 1, 101, 101);
	s.Standing(here, ObjectType, 71, 17, ObjectNeutral, 101, 102);
	s.Standing(here, ObjectType, 72, 8, ObjectNeutral, 101, 103);
	s.Standing(here, ObjectType, 73, 5, ObjectNeutral, 101, 104);
	s.Standing(here, ObjectType, 74, 5, ObjectOpened, 101, 105);
	s.Standing(here, ObjectType, 75, 54, ObjectNeutral, 101, 106);
	s.Standing(here, ObjectType, 76, 106, ObjectNeutral, 101, 107);
	s.Standing(here, ObjectType, 77, 354, ObjectNeutral, 101, 108);
	s.Standing(here, ObjectType, 78, 26, ObjectNeutral, 101, 109);
	s.Standing(here, ObjectType, 79, 294, ObjectNeutral, 101, 110);
	s.Standing(here, ObjectType, 80, 294, ObjectOpened, 101, 111);
	s.Standing(here, ObjectType, 81, 129, ObjectNeutral, 101, 112);
	s.Standing(here, ObjectType, 82, 192, ObjectNeutral, 101, 113);
	s.Standing(here, ObjectType, 83, 130, ObjectNeutral, 101, 114);
	s.Standing(here, ObjectType, 84, 2, ObjectNeutral, 101, 115).At(G::UnitData,
		s.Make(PathBytes).At(ObjLinkRecord, s.Make(PathBytes).At<uint16_t>(ShrineNameId, 4000).Address()).Address());
	s.Standing(here, ObjectType, 91, 59, ObjectOpened, 101, 116).At(G::UnitData, s.Make(PathBytes).At<uint8_t>(ObjPortalLevel, 1).Address());
	s.Standing(here, ObjectType, 92, 59, ObjectOpened, 101, 117).At(G::UnitData,
		s.Make(PathBytes).At<uint8_t>(ObjPortalLevel, 40).Text(ObjPortalOwner, "Gone").Address());
	s.Standing(here, ObjectType, 93, 60, ObjectNeutral, 101, 118);
	s.Standing(here, ObjectType, 94, 119, ObjectNeutral, 101, 119);
	s.Standing(here, ObjectType, 95, 267, ObjectNeutral, 102, 101);
	s.Standing(here, ObjectType, 96, 100, ObjectNeutral, 102, 102);
	s.Standing(here, ObjectType, 97, 74, ObjectNeutral, 102, 103);
	s.Standing(here, ObjectType, 98, 74, ObjectOpened, 102, 104);
	s.Standing(here, ObjectType, 99, 366, ObjectNeutral, 102, 105);
	s.Standing(here, ObjectType, 100, 565, ObjectNeutral, 102, 106);
	s.Standing(here, ObjectType, 101, 394, ObjectNeutral, 102, 107);

	// Ways out: loaded, walked through, and known only from the level's presets.
	s.WarpNode(here, 3, 20, false);
	s.WarpNode(here, 4, 8, false);
	s.WarpNode(here, 5, 66, false);
	s.WarpNode(here, 7, 21, true);
	s.Standing(here, WarpType, 110, 3 | (WarpIdMask + 1), 0, 103, 101);
	s.Standing(here, WarpType, 111, 4, 0, 103, 102);
	s.Standing(here, WarpType, 112, 5, 0, 103, 103);
	s.Standing(here, WarpType, 113, 7, 0, 103, 104);
	s.Preset(here, WarpType, 4, 3, 2);                // the loaded one's own preset
	s.WarpNode(unloaded, 6, 9, false);
	s.Preset(unloaded, WarpType, 6, 10, 12);
	s.WarpNode(beyond, 8, 20, false);
	s.Preset(beyond, WarpType, 8, 5, 5);
	areas = {{6, 20, 20, 32, 8, 4}, {7, 20, 28, 32, 40, 6}, {5, 0, 0, 20, 40, 6}, {40, 900, 900, 10, 10, 1}};

	// What stands in the other rooms: beside is around the player, beyond only for the wider read.
	s.Monster(beside, 20, 1, 1, 150, 110);
	s.Monster(beyond, 21, 1, 1, 191, 110);
	s.Monster(beyond, 22, 1, MonsterDead, 192, 110);
	s.Monster(foreign, 23, 1, 1, 110, 150);
	maps = {{.path = "data\\global\\tiles\\act1\\crypt\\cryptcountess1.ds1", .tileX = 20, .tileY = 20},
		{.path = "data\\global\\tiles\\act1\\graveyard\\gravey.ds1", .tileX = 28, .tileY = 20},
		{.path = "data\\global\\tiles\\act2\\sewer\\sewerad.ds1", .tileX = 36, .tileY = 20}};
	questFlags = {{EntityModel::TowerQuestRow, uint16_t{0x0004}}};

	std::vector<EntityModel::Entity> entities;
	const auto read = [&](bool scanner) {
		return NativeEntities::ReadPlayer(s.player.Address(), s.tables.Address(), Me, Session, entities,
			scanner ? NativeEntities::Reach::Everything() : NativeEntities::Reach{}, {.roster = roster});
	};
	(void)NativeEntities::TakeDeadMonsters();
	Check(read(true), "the scanner reads the marsh");
	Same(entities, {
		R"(id=1 kind=1 cat=1 at=111,110 "#3013" unit=1)",
		R"(id=3 kind=1 cat=1 at=112,110 "#3220 #3014" unit=1 important=1 ranged=1 flags=4 nature="<DemonID>" details="#700, <strScaryMonDesc1>" enchantment=36 enchantment=9)",
		R"(id=4 kind=1 cat=1 at=113,112 "The Countess" unit=1 important=1 boss=1 flags=2 rank="Unique")",
		R"(id=5 kind=1 cat=1 at=114,110 "#3058" unit=1 important=1 resurrector=1 boss=1)",
		R"(id=6 kind=1 cat=1 at=115,110 "#3497" unit=1 immobile=1 ranged=1)",
		R"(id=7 kind=1 cat=1 at=116,110 "#3206" unit=1 immobile=1 resurrector=1)",
		R"(id=15 kind=0 cat=2 at=116,112 "#2900" unit=1 alert=1)",
		R"(id=60 kind=7 cat=12 at=105,112 "Friend" unit=0)",
		R"(id=50 kind=6 cat=14 at=106,112 "your corpse" unit=0 own=1)",
		R"(id=51 kind=6 cat=14 at=105,113 "Fallen's corpse" unit=0)",
		R"(id=70 kind=2 cat=9 at=101,101 "Rogue fountain" unit=2 place=6619238 landmark=1)",
		R"(id=71 kind=2 cat=15 at=101,102 "<StoneAlpha>, upward drop" unit=2 world="<StoneAlpha>" quest=1 cairn=1 width=3 height=2)",
		R"(id=72 kind=2 cat=15 at=101,103 "<TowerTome>" unit=2 key="TowerTome" tome=1 width=3 height=2)",
		R"(id=73 kind=2 cat=7 at=101,104 "<LargeChest>" unit=2 key="LargeChest" container=1 width=3 height=2)",
		R"(id=75 kind=2 cat=7 at=101,106 "<RogueCorpse>" unit=2 key="RogueCorpse" container=1 corpse=1 width=3 height=2)",
		R"(id=76 kind=2 cat=7 at=101,107 "<WeaponRack>" unit=2 key="WeaponRack" container=1 rack=1 width=3 height=2)",
		R"(id=77 kind=2 cat=15 at=101,108 "Radiant <GlowingChest>" unit=2 container=1 quest=1 width=3 height=2)",
		R"(id=78 kind=2 cat=15 at=101,109 "<Gibbet>" unit=2 key="Gibbet" quest=1 width=3 height=2)",
		R"(id=79 kind=2 cat=9 at=101,110 "#3225" unit=2 shut=1 span=3)",
		R"(id=80 kind=2 cat=9 at=101,111 "#3227" unit=2 open=1)",
		R"(id=81 kind=2 cat=9 at=101,112 "<Panel>" unit=2 key="Panel" width=3 height=2 secret=1)",
		R"(id=82 kind=2 cat=9 at=101,113 "<Pad>" unit=2 key="Pad" pad=192 width=3 height=2)",
		R"(id=83 kind=2 cat=6 at=101,114 "<Well>" unit=2 key="Well" well=1 width=3 height=2)",
		R"(id=84 kind=2 cat=6 at=101,115 "#4000" unit=2 width=3 height=2)",
		R"(id=91 kind=4 cat=4 at=101,116 "Friend's portal" unit=2 to=1 owner="Friend")",
		R"(id=92 kind=4 cat=4 at=101,117 "Gone's portal" unit=2 to=40 owner="Gone")",
		R"(id=93 kind=4 cat=4 at=101,118 "<HellGate>" unit=2 key="HellGate" width=3 height=2)",
		R"(id=94 kind=4 cat=5 at=101,119 "<Waypoint>" unit=2 place=6619256 key="Waypoint" width=3 height=2)",
		R"(id=95 kind=2 cat=8 at=102,101 "<bank>" unit=2 place=6684774 key="bank" width=3 height=2)",
		R"(id=96 kind=4 cat=3 at=102,102 "<L73>" unit=2 place=6684775 to=73 key="L73" width=3 height=2)",
		R"(id=97 kind=4 cat=3 at=102,103 "<Trapdoor>" unit=2 place=6684776 key="Trapdoor" width=3 height=2)",
		R"(id=98 kind=4 cat=3 at=102,104 "<To L21>" unit=2 place=6684777 to=21 key="To L21")",
		R"(id=99 kind=4 cat=3 at=102,105 "<SewerStairs>" unit=2 key="SewerStairs" width=3 height=2)",
		R"(id=100 kind=4 cat=4 at=102,106 "<LastPortal>" unit=2 key="LastPortal" width=3 height=2)",
		R"(id=101 kind=2 cat=15 at=102,107 "<Seal> 3" unit=2 world="<Seal>" quest=1 seal=3 width=3 height=2)",
		R"(id=110 kind=4 cat=15 at=103,101 "<To L20>" unit=5 place=6750310 to=20 key="To L20")",
		R"(id=111 kind=4 cat=3 at=103,102 "<To L8>" unit=5 place=6750311 to=8 key="To L8")",
		R"(id=112 kind=4 cat=3 at=103,103 "<To L66>: four-pointed star" unit=5 place=6750312 to=66 key="To L66" world="<To L66>")",
		R"(id=20 kind=1 cat=1 at=150,110 "#3013" unit=1)",
		R"(id=62 kind=7 cat=12 at=190,110 "Scout" unit=0)",
		R"(id=21 kind=1 cat=1 at=191,110 "#3013" unit=1)",
		R"(id=9 kind=4 cat=15 at=185,105 "<To L20>" place=12124266 to=20 key="To L20")",
		R"(id=7 kind=4 cat=3 at=230,112 "<To L9>" place=15073393 to=9 key="To L9")",
		R"(id=7 kind=4 cat=3 at=180,139 "<L7>" place=11796620 to=7 key="L7")",
		R"(id=5 kind=4 cat=3 at=100,120 "<L5>" place=6553721 to=5 key="L5")",
		R"(id=4294967294 kind=2 cat=15 at=113,112 "<The Countess>" place=8589934593 questBoss=1)",
		R"(id=63 kind=7 cat=12 at=300,310 "Far")",
	}, "the scanner's whole list of the marsh");
	Check(NativeEntities::LastDeadMonsters() == std::vector<uint32_t>{11, 12, 13, 14, 22}, "the scanner's dead");
	const auto usable = NativeEntities::LastUsableCorpses();
	Check(usable.skillReady && usable.playerId == Me && usable.readMs && usable.player.x == 110 && usable.player.y == 110, "the corpses are the Necromancer's");
	Check(usable.ids == std::vector<uint32_t>{11, 14} && usable.corpses.size() == 2 && usable.corpses[0].x == 111 && usable.corpses[1].x == 114,
		"only those near by that no skill has used");
	Check(NativeEntities::LastPlayerClass() == NecromancerClass, "the read keeps the player's class");
	Check(QuestSeals::Left(Session) == static_cast<int>(QuestSeals::Count), "a shut seal is counted");

	Check(read(false), "the nearby read of the marsh");
	Same(entities, {
		R"(id=1 kind=1 cat=1 at=111,110 "#3013" unit=1)",
		R"(id=3 kind=1 cat=1 at=112,110 "#3220 #3014" unit=1 important=1 ranged=1 flags=4 nature="<DemonID>" details="#700, <strScaryMonDesc1>" enchantment=36 enchantment=9)",
		R"(id=4 kind=1 cat=1 at=113,112 "The Countess" unit=1 important=1 boss=1 flags=2 rank="Unique")",
		R"(id=5 kind=1 cat=1 at=114,110 "#3058" unit=1 important=1 resurrector=1 boss=1)",
		R"(id=6 kind=1 cat=1 at=115,110 "#3497" unit=1 immobile=1 ranged=1)",
		R"(id=7 kind=1 cat=1 at=116,110 "#3206" unit=1 immobile=1 resurrector=1)",
		R"(id=15 kind=0 cat=2 at=116,112 "#2900" unit=1 alert=1)",
		R"(id=60 kind=7 cat=12 at=105,112 "Friend" unit=0)",
		R"(id=50 kind=6 cat=14 at=106,112 "your corpse" unit=0 own=1)",
		R"(id=51 kind=6 cat=14 at=105,113 "Fallen's corpse" unit=0)",
		R"(id=70 kind=2 cat=9 at=101,101 "Rogue fountain" unit=2 place=6619238 landmark=1)",
		R"(id=71 kind=2 cat=15 at=101,102 "<StoneAlpha>, upward drop" unit=2 world="<StoneAlpha>" quest=1 cairn=1 width=3 height=2)",
		R"(id=72 kind=2 cat=15 at=101,103 "<TowerTome>" unit=2 key="TowerTome" tome=1 width=3 height=2)",
		R"(id=73 kind=2 cat=7 at=101,104 "<LargeChest>" unit=2 key="LargeChest" container=1 width=3 height=2)",
		R"(id=75 kind=2 cat=7 at=101,106 "<RogueCorpse>" unit=2 key="RogueCorpse" container=1 corpse=1 width=3 height=2)",
		R"(id=76 kind=2 cat=7 at=101,107 "<WeaponRack>" unit=2 key="WeaponRack" container=1 rack=1 width=3 height=2)",
		R"(id=77 kind=2 cat=15 at=101,108 "Radiant <GlowingChest>" unit=2 container=1 quest=1 width=3 height=2)",
		R"(id=78 kind=2 cat=15 at=101,109 "<Gibbet>" unit=2 key="Gibbet" quest=1 width=3 height=2)",
		R"(id=79 kind=2 cat=9 at=101,110 "#3225" unit=2 shut=1 span=3)",
		R"(id=80 kind=2 cat=9 at=101,111 "#3227" unit=2 open=1)",
		R"(id=81 kind=2 cat=9 at=101,112 "<Panel>" unit=2 key="Panel" width=3 height=2 secret=1)",
		R"(id=82 kind=2 cat=9 at=101,113 "<Pad>" unit=2 key="Pad" pad=192 width=3 height=2)",
		R"(id=83 kind=2 cat=6 at=101,114 "<Well>" unit=2 key="Well" well=1 width=3 height=2)",
		R"(id=84 kind=2 cat=6 at=101,115 "#4000" unit=2 width=3 height=2)",
		R"(id=91 kind=4 cat=4 at=101,116 "Friend's portal" unit=2 to=1 owner="Friend")",
		R"(id=92 kind=4 cat=4 at=101,117 "Gone's portal" unit=2 to=40 owner="Gone")",
		R"(id=93 kind=4 cat=4 at=101,118 "<HellGate>" unit=2 key="HellGate" width=3 height=2)",
		R"(id=94 kind=4 cat=5 at=101,119 "<Waypoint>" unit=2 place=6619256 key="Waypoint" width=3 height=2)",
		R"(id=95 kind=2 cat=8 at=102,101 "<bank>" unit=2 place=6684774 key="bank" width=3 height=2)",
		R"(id=96 kind=4 cat=3 at=102,102 "<L73>" unit=2 place=6684775 to=73 key="L73" width=3 height=2)",
		R"(id=97 kind=4 cat=3 at=102,103 "<Trapdoor>" unit=2 place=6684776 key="Trapdoor" width=3 height=2)",
		R"(id=98 kind=4 cat=3 at=102,104 "<To L21>" unit=2 place=6684777 to=21 key="To L21")",
		R"(id=99 kind=4 cat=3 at=102,105 "<SewerStairs>" unit=2 key="SewerStairs" width=3 height=2)",
		R"(id=100 kind=4 cat=4 at=102,106 "<LastPortal>" unit=2 key="LastPortal" width=3 height=2)",
		R"(id=101 kind=2 cat=15 at=102,107 "<Seal> 3" unit=2 world="<Seal>" quest=1 seal=3 width=3 height=2)",
		R"(id=110 kind=4 cat=15 at=103,101 "<To L20>" unit=5 place=6750310 to=20 key="To L20")",
		R"(id=111 kind=4 cat=3 at=103,102 "<To L8>" unit=5 place=6750311 to=8 key="To L8")",
		R"(id=112 kind=4 cat=3 at=103,103 "<To L66>: four-pointed star" unit=5 place=6750312 to=66 key="To L66" world="<To L66>")",
		R"(id=20 kind=1 cat=1 at=150,110 "#3013" unit=1)",
		R"(id=62 kind=7 cat=12 at=190,110 "Scout")",
		R"(id=63 kind=7 cat=12 at=300,310 "Far")",
	}, "the nearby list of the marsh");
	Check(NativeEntities::LastDeadMonsters() == std::vector<uint32_t>{11, 12, 13, 14}, "the nearby read's dead");
	Check(NativeEntities::TakeDeadMonsters() == std::vector<uint32_t>{11, 12, 13, 14, 22}, "every read's dead are kept until taken");
	Check(NativeEntities::TakeDeadMonsters().empty(), "and taken once");

	// A read that fails half way names no dead of its own and clears the list, but the dead it met are kept.
	Block& looped = s.Monster(here, 24, 1, MonsterDead, 111, 115).first;
	looped.At(G::UnitNext, looped.Address());
	Check(!read(false) && entities.empty(), "a unit list that loops is refused");
	Check(NativeEntities::LastDeadMonsters().empty() && NativeEntities::LastUsableCorpses().ids.size() == 2, "the last good read's corpses stay");
	Check(NativeEntities::TakeDeadMonsters() == std::vector<uint32_t>{11, 12, 13, 14, 24}, "the dead met on the way are not lost");

	// The bosses: the Countess's unit stands in for her spawn, and once seen she is listed without it.
	looped.At<uintptr_t>(G::UnitNext, 0);
	countess.At<uint32_t>(G::UnitMode, 1).At<uint32_t>(G::UnitClass, 1);
	const auto bosses = [&] {
		std::vector<EntityModel::Entity> found;
		Check(read(true), "the bosses are read");
		for (const auto& entity : entities) if (entity.questBoss) found.push_back(entity);
		return found;
	};
	Same(bosses(), {R"(id=4294967294 kind=2 cat=15 at=121,170 "<The Countess>" place=8589934593 quest=1 questBoss=1)"}, "a boss seen once stays listed at her spawn");
	NativeEntities::SetQuestBossesEverywhere(true);
	Same(bosses(), {
		R"(id=4294967294 kind=2 cat=15 at=121,170 "<The Countess>" place=8589934593 quest=1 questBoss=1)",
		R"(id=4294967295 kind=2 cat=15 at=188,174 "<Bloodraven>" place=8589934592 quest=1 questBoss=1)",
	}, "every boss not killed, when they are listed from the spawn");
	NativeEntities::SetQuestBossesEverywhere(false);
	NativeEntities::SetQuestBossesListed(false);
	Check(bosses().empty(), "none when they are switched off");
	NativeEntities::SetQuestBossesListed(true);

	// The roster on its own.
	std::vector<EntityModel::RosterPortals> portals;
	Check(NativeEntities::ReadRosterPortals(portals) && portals.size() == party.size() && portals[1].owner == "Friend" && portals[1].local == 91, "the roster's portals");
	std::vector<CorpseMemory::Owner> owners;
	Check(NativeEntities::ReadRosterCorpses(Me, owners) && owners.size() == party.size() && owners[1].partyMember && !owners[5].partyMember, "the roster's owners");
	std::vector<EntityModel::Entity> others;
	Check(NativeEntities::ReadPlayersHere(s.player.Address(), Me, 6, others), "the others here are read");
	Same(others, {R"(id=60 kind=7 cat=12 at=105,112 "Friend")", R"(id=62 kind=7 cat=12 at=190,110 "Scout")"}, "the others here");
	const auto item = [&](uint32_t magic) {
		Block& unit = s.Make(UnitBytes).At(G::UnitType, G::ItemUnitType).At<uint32_t>(G::UnitId, 201);
		return unit.At(UnitInventory, s.Make(0x60).At(0, magic).At(InventoryOwner, unit.Address()).At<uint32_t>(InventoryLinkId, 201)
			.At<uint32_t>(InventoryItemCount, 2).Address()).Address();
	};
	Check(NativeEntities::FilledSockets(item(InventoryMagic)) == 2u && !NativeEntities::FilledSockets(item(0)), "the filled sockets are counted");
	size_t containers = 0, total = 0;
	Check(NativeEntities::CountContainerRowsAt(s.tables.Address(), containers, total) && containers == 4 && total == ObjectRows, "the container rows are counted");
}

// Harrogath: townsfolk loaded, stood in for by their presets, placed by markers and taken away.
void Town() {
	using namespace LevelExitLayout;
	constexpr uint64_t Session = 12;
	Scene s;
	Block& town = s.Level(109);
	auto here = s.MakeRoom(town, 20, 20), beside = s.MakeRoom(town, 28, 20), beyond = s.MakeRoom(town, 36, 20);
	town.At(LevelFirstRoom, here.logical->Address());
	here.logical->At(RoomNext, beside.logical->Address());
	beside.logical->At(RoomNext, beyond.logical->Address());
	s.Neighbours(here, {&beside});
	s.Neighbours(beside, {&here, &beyond});
	pets.clear(); ownedUnit = 0; maps.clear(); areas.clear();
	questFlags = {{37, uint16_t{0x0001}}}; // Anya rescued and rewarded: she is in town, and he is not
	for (const uint32_t row : {511u, 512u, 513u, 514u, 515u, 520u}) s.Townsperson(row, static_cast<uint16_t>(2000 + row));
	s.monsters.At<uint8_t>(516 * MonStatStride + MonFlagsA, FlagNpc).At<uint16_t>(516 * MonStatStride + MonNameId, 2516);
	s.Moving(here, s.player, G::PlayerType, Me, WarlockClass, 1, 110, 110);
	s.Monster(here, 30, 511, 1, 111, 110);
	s.Monster(here, 31, 520, 1, 112, 110);
	s.Preset(here, MonsterType, 511, 5, 5);
	s.Preset(beside, MonsterType, 513, 6, 6);         // around the player without a unit: not there
	s.Preset(beyond, MonsterType, 515, 7, 7);
	s.Preset(beyond, MonsterType, 516, 8, 8);         // nobody to talk to
	s.Preset(beyond, ObjectType, 459, 9, 9);          // Anya's marker
	s.Preset(beyond, ObjectType, 461, 10, 10);        // Nihlathak's
	std::vector<EntityModel::Entity> entities;
	Check(NativeEntities::ReadPlayer(s.player.Address(), s.tables.Address(), Me, Session, entities,
		NativeEntities::Reach::Everything()), "the scanner reads the town");
	Same(entities, {
		R"(id=30 kind=0 cat=2 at=111,110 "#2511" unit=1 place=512)",
		R"(id=31 kind=0 cat=2 at=112,110 "#2520" unit=1 place=521)",
		R"(id=516 kind=0 cat=2 at=187,107 "#2515" place=516)",
		R"(id=513 kind=0 cat=2 at=189,109 "#2512" place=513)",
	}, "the scanner's whole list of the town");
	Check(NativeEntities::TownPresets() == " 511x1 512x1 513x1 515x1", "the town's presets, for the log");
	Check(NativeEntities::GoneTownNpcs() == std::vector<uint64_t>{TownNpcs::Identity(514)}, "Nihlathak is gone from town");
	Check(!NativeEntities::LastUsableCorpses().skillReady && NativeEntities::LastPlayerClass() == WarlockClass, "a Warlock without a hurt demon waits");
}
}

int main() {
	Strings::Select(Strings::Language::enUS);
	AllVerified();
	Wilderness();
	Town();
	Passed();
	return 0;
}
