#include "native_entities.h"
#include "native_entities_monsters.h"
#include "native_entities_support.h"
#include "entity_layout.h"
#include "generated/level_flags.h"
#include "localization.h"
#include "native_memory.h"
#include "native_pets.h"
#include "speech_strings.h"
#include "ui_text.h"
#include <windows.h>
#include <algorithm>
#include <utility>
#include <vector>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitType, GroundItemLayout::UnitClass, GroundItemLayout::UnitId, GroundItemLayout::UnitMode,
	GroundItemLayout::UnitData;
using NativeMemory::Peek;
static_assert(std::tuple_size_v<decltype(EntityModel::EnemyTraits::enchantments)> == MonsterPlate::Slots);
// A corpse that has been raised, exploded or otherwise used carries a udead state.
bool UsedCorpse(uintptr_t unit, uintptr_t tablesAddress) {
	uintptr_t stats = 0, mask = 0;
	int32_t extended = 0;
	uint64_t states = 0;
	if (!Peek(unit + UnitStats, stats)) return true;
	if (!stats) return false;
	if (!Peek(stats + StatsExtended, extended)) return true;
	if (extended >= 0) return false; // no active states at all
	if (!Peek(tablesAddress + UdeadStateMask, mask) || !mask || !Peek(tablesAddress + StateCount, states) || states > MaxStates) return true;
	constexpr size_t MaxWords = (MaxStates + 31) >> 5;
	const size_t words = static_cast<size_t>((states + 31) >> 5);
	std::array<uint32_t, MaxWords> udead{}, active{};
	if (!NativeMemory::Copy(mask, udead.data(), words * sizeof(uint32_t))
		|| !NativeMemory::Copy(stats + StatsActiveStates, active.data(), words * sizeof(uint32_t))) return true;
	for (size_t i = 0; i < words; ++i) if (udead[i] & active[i]) return true;
	return false;
}
int Stat(uintptr_t unit, int stat) noexcept {
	__try { return reinterpret_cast<int(*)(uintptr_t, int, uint32_t)>(Verified().base + GetStat)(unit, stat, 0); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
// A champion's, unique's or super unique's name from its string ids, as the game
// composes it before caching it; empty for an ordinary monster.
std::string ComposedName(uintptr_t data) {
	std::array<uint16_t, MonNameParts> ids{};
	if (!NativeMemory::Copy(data + MonNameIds, ids.data(), sizeof(ids)) || ids[0] == NoText) return {};
	const auto format = Localization::Text(ids[0]);
	if (ids[1] == NoText) return MonsterPlate::Form(format);
	std::vector<std::string> parts;
	for (size_t i = 1; i < ids.size() && ids[i] != NoText; ++i) parts.push_back(Localization::Text(ids[i]));
	return MonsterPlate::Compose(format, parts);
}
std::string IndividualName(uintptr_t unit) {
	uintptr_t data = 0, cached = 0;
	if (!Peek(unit + UnitData, data) || !data) return {};
	std::string name;
	if (Peek(data + MonCachedName, cached)) name = UiText::Clean(CString(cached, MaxNameBytes));
	return name.empty() ? UiText::Clean(ComposedName(data)) : name;
}
bool HasOverlay(uintptr_t unit, int32_t id) {
	uintptr_t graphics = 0, node = 0;
	if (!Peek(unit + UnitGraphics, graphics) || !graphics || !Peek(graphics + GraphicsOverlays, node)) return false;
	for (size_t i = 0; node && i < MaxOverlays; ++i) {
		int32_t overlay = 0;
		if (!Peek(node + OverlayId, overlay)) return false;
		if (overlay == id) return true;
		if (!Peek(node + OverlayNext, node)) return false;
	}
	return false;
}
}

std::optional<Pierce> PlayerPierce(uintptr_t player) {
	if (!Verified().immunities) return std::nullopt;
	Pierce pierce{};
	for (size_t i = 0; i < pierce.size(); ++i) pierce[i] = Stat(player, MonsterPlate::Immunities[i].pierce);
	return pierce;
}
// The player's table bank, as ReadMonster reads every monster's row: a monster and the
// player it is near share the game's bank (Unit+0x1BD, docs/summons-and-corpses-re.md §8).
bool UsableCorpse(uintptr_t unit, uintptr_t tablesAddress, const Tables& tables) {
	uint32_t mode = 0, classId = 0;
	int16_t extra = -1;
	uintptr_t rows = 0;
	uint64_t count = 0;
	uint8_t flags = 0;
	return Peek(unit + UnitMode, mode) && mode == MonsterDead && Peek(unit + UnitClass, classId) && classId < tables.monsterCount
		&& Peek(tables.monsters + classId * MonStatStride + MonStatsExtra, extra) && extra >= 0
		&& Peek(tablesAddress + MonStats2, rows) && rows && Peek(tablesAddress + MonStats2Count, count)
		&& static_cast<uint64_t>(extra) < count && Peek(rows + static_cast<uintptr_t>(extra) * MonStats2Stride + MonStats2Flags, flags)
		&& (flags & CorpseSelectable) && !UsedCorpse(unit, tablesAddress);
}
std::optional<uint32_t> DeadMonster(uintptr_t unit) {
	uint32_t mode = 0, id = 0;
	if (!Peek(unit + UnitMode, mode) || (mode != MonsterDeath && mode != MonsterDead) || !Peek(unit + UnitId, id)) return std::nullopt;
	return id;
}
// A player's pet -- a summon, the hireling, a bound demon -- is neither an NPC nor an
// enemy: every summon is Align 1, a bound demon keeps its hostile class, and the
// hireling's own flag marks no summon (docs/summons-and-corpses-re.md §3).
bool ReadMonster(uintptr_t unit, uintptr_t room, const Tables& tables, const std::optional<Pierce>& pierce,
	const std::unordered_set<uint32_t>& pets, EntityModel::Entity& entity) {
	uint32_t mode = 0, classId = 0, flags = 0;
	uintptr_t data = 0;
	if (!Peek(unit + UnitMode, mode) || mode == MonsterDeath || mode == MonsterDead
		|| !Peek(unit + UnitFlags1, flags) || (flags & (ForcedDead | PlayerMinion))
		|| !Peek(unit + UnitClass, classId) || classId >= tables.monsterCount
		|| !Peek(unit + UnitId, entity.id) || pets.contains(entity.id) || NativePets::PlayerOwned(unit)
		|| !DynamicPosition(unit, room, entity.position)) return false;
	// A level's critters are scenery, hostile Align or not: the larvae of Duriel's lair (a tester, 2026-10-24).
	if (Generated::CritterMonster(classId)) return false;
	entity.immobile = Generated::ImmobileMonster(classId);
	const uintptr_t row = tables.monsters + classId * MonStatStride;
	uint16_t nameId = 0;
	uint8_t align = 0, flagsA = 0;
	if (!Peek(row + MonNameId, nameId) || !nameId || !Peek(row + MonAlign, align) || !Peek(row + MonFlagsA, flagsA)) return false;
	// The HUD nameplate rule (0xC0420): a hostile plate needs a killable,
	// non-interact monster. Hidden helper units ("an evil force") fail it.
	const bool hostile = align == AlignHostile && !(flagsA & FlagNpc);
	if (hostile && !(flagsA & FlagKillable)) return false;
	if (!hostile && !Talks(flagsA)) return false;
	MonsterPlate::Plate plate;
	entity.kind = hostile ? EntityModel::Kind::Enemy : EntityModel::Kind::Npc;
	entity.category = hostile ? EntityModel::Category::Enemy : EntityModel::Category::Npc;
	if (!hostile && (flagsA & FlagNpc) && Verified().npcAlerts) entity.npcAlert = HasOverlay(unit, NpcAlertOverlay);
	if (hostile && Verified().plate && Peek(unit + UnitData, data) && data && Peek(data + MonRarityFlags, entity.enemy.flags)
		&& NativeMemory::Copy(data + MonEnchantments, entity.enemy.enchantments.data(), entity.enemy.enchantments.size()))
		plate = MonsterPlate::Read(entity.enemy.flags, entity.enemy.enchantments, flagsA, *Verified().plate);
	if (hostile && pierce && (classId < MonsterPlate::UberFirst || classId > MonsterPlate::UberLast)) {
		std::array<int, MonsterPlate::Immunities.size()> resist{};
		for (size_t i = 0; i < resist.size(); ++i) resist[i] = Stat(unit, MonsterPlate::Immunities[i].resist);
		plate.immunities = MonsterPlate::Immune(resist, *pierce);
	}
	if (hostile) {
		uint8_t bossFlags = 0, rangedFlags = 0;
		if (Peek(row + MonFlagsBoss, bossFlags)) {
			entity.enemy.important = (bossFlags & (FlagBoss | FlagPrimeEvil)) != 0;
			entity.enemy.boss = (bossFlags & (FlagBoss | FlagPrimeEvil)) != 0;
		}
		if (Peek(row + MonFlagsRanged, rangedFlags)) entity.enemy.ranged = (rangedFlags & FlagRanged) != 0;
		// The catapults (monstats AI Catapult, *hcIdx 497-500) lob their charged balls from afar, but
		// leave rangedtype empty: the archer's cue too (a tester, 2026-10-27).
		constexpr std::array<uint32_t, 4> CatapultClasses{497, 498, 499, 500};
		entity.enemy.ranged |= std::find(CatapultClasses.begin(), CatapultClasses.end(), classId) != CatapultClasses.end();
		// *hcIdx values of the FallenShaman, FetishShaman, GreaterMummy, MummyGenerator (the
		// Sarcophagus, which spawns mummies), VileMother (the Flesh Spawner's family, which
		// bears its young until killed) and the standing spawners FoulCrowNest, MosquitoNest,
		// MinionSpawner and GenericSpawner (nests and Act V huts) AI rows in the game's monstats.txt.
		constexpr std::array<uint32_t, 50> ShamanClasses{58, 59, 60, 61, 62, 278, 279, 280, 281, 282,
			645, 646, 647, 662, 663, 664, 101, 102, 103, 104, 105, 228, 229, 667, 668, 669, 670,
			298, 299, 300, 675, 676, 206, 207, 208, 209, 334, 335, 336, 337,
			484, 485, 486, 487, 488, 489, 490, 491, 710, 528};
		entity.enemy.resurrector = std::find(ShamanClasses.begin(), ShamanClasses.end(), classId) != ShamanClasses.end();
		uint16_t rarity = 0;
		if (Peek(unit + UnitData, data) && data && Peek(data + MonRarityFlags, rarity)) {
			entity.enemy.important |= (rarity & MonEliteMask) != 0;
			entity.enemy.boss |= (rarity & MonSuperUnique) != 0;
		}
	}
	entity.name = IndividualName(unit);
	const bool named = !entity.name.empty();
	if (entity.name.empty()) entity.name = UiText::Clean(Localization::Text(nameId));
	if (plate.rank != MonsterPlate::Rank::Normal || !plate.immunities.empty()) {
		const auto& strings = Strings::Current();
		const auto said = MonsterPlate::Say(plate, entity.name, named, {
			[](uint32_t id) { return Localization::Text(id); }, [](std::string_view key) { return Localization::Text(key); },
			strings.monsterUnique, strings.listSeparator});
		entity.enemy.rank = UiText::Clean(said.rank);
		entity.enemy.nature = UiText::Clean(said.nature);
		entity.enemy.details = UiText::Clean(said.details);
	}
	if (entity.name.empty()) return false;
	// Rows the game leaves unnamed all resolve to the same placeholder label
	// ("an evil force"): decoration and helper units, never worth announcing.
	const auto& placeholder = PlaceholderName();
	return placeholder.empty() || entity.name != placeholder;
}
std::string NpcName(const Tables& tables, uint32_t classId) {
	if (classId >= tables.monsterCount) return {};
	const uintptr_t row = tables.monsters + classId * MonStatStride;
	uint16_t nameId = 0;
	uint8_t flagsA = 0;
	if (!Peek(row + MonFlagsA, flagsA) || !(flagsA & FlagNpc) || !Talks(flagsA) || !Peek(row + MonNameId, nameId) || !nameId) return {};
	auto name = UiText::Clean(Localization::Text(nameId));
	return name == PlaceholderName() ? std::string{} : name;
}

std::optional<std::string> SummonName(uintptr_t unit, const NativePets::Pet& pet) {
	const NativeMemory::ReadScope scope;
	uint32_t type = 0, id = 0, classId = 0, mode = 0, flags = 0;
	if (!unit || !Peek(unit + UnitType, type) || type != MonsterType
		|| !Peek(unit + UnitId, id) || id != pet.id || !Peek(unit + UnitClass, classId) || classId != pet.classId
		|| !Peek(unit + UnitMode, mode) || mode == MonsterDeath || mode == MonsterDead
		|| !Peek(unit + UnitFlags1, flags) || (flags & ForcedDead)) return std::nullopt;
	return IndividualName(unit);
}

bool CorpseSkillReady(uint32_t playerClass, uint32_t playerId, const std::vector<NativePets::Pet>& pets) {
	return playerClass == NecromancerClass || (playerClass == WarlockClass && std::any_of(pets.begin(), pets.end(),
		[&](const NativePets::Pet& pet) { return pet.owner == playerId && pet.type == EngorgePetType && pet.life >= 0 && pet.life < 100; }));
}
}
