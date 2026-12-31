#pragma once
#include "corpse_memory.h"
#include "entity_model.h"
#include "native_level_exits.h"
#include "native_pets.h"
#include <D2RLPlugin/api.h>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Live monsters / NPCs / other players / world objects in the local player's room and its
// neighbours, with the game's own localized names. Guarded reads only; the
// native name resolver is never called because it allocates.
namespace D2RAccess::NativeEntities {
bool Initialize(const D2RL::PluginContext* context);
// Absent for a stale or dying summon, empty for one without an individual name.
std::optional<std::string> SummonName(uintptr_t unit, const NativePets::Pet& pet);
// How many gems, runes or jewels sit in an item's sockets; unknown when unverified or unreadable.
std::optional<uint32_t> FilledSockets(uintptr_t unit);
// How far past the live units around the player a read goes. Distant presets are opt-in for the scanner.
// Proximity speech and spatial loops keep the nearby, live-unit-only snapshot.
struct Reach {
	bool distantExits = false; // the level's exits, from its presets
	// A second, narrower opt-in: the boundaries with the areas
	// of the act that touch this one (native_level_areas.h). Those are LEVEL-WIDE
	// by nature -- the Blood Moor is 77 steps from the middle of the encampment --
	// so they belong to the catalogue and to a target chosen from it, and not
	// to the short-range directional scan, which answers "what is near me".
	bool levelBearings = false;
	// Every loaded room of the player's level, not only the
	// player's room and its neighbours: the scanner's reach, and the reach of what
	// follows a thing the scanner named (the user, 2026-09-28).
	bool wholeLevel = false;
	bool townNpcs = false; // a town's NPCs from anywhere in it (docs/entity-scan.md#town-npcs)
	// The kill quests' bosses from the level's presets while their
	// switch is on (quest_bosses.h): for the scanner, the target and the quest loops.
	bool questBosses = false;
	static constexpr Reach Everything() { return {true, true, true, true, true}; }
};
bool Read(uint32_t playerId, uint64_t session, std::vector<EntityModel::Entity>& output, const Reach& reach = {});
// What is cheap enough to read in every update of a walk or a fight, of the player's room and its neighbours: no names, nothing
// kept. `living` stands for which monsters live there, townsfolk and pets among them: another when one comes, goes or dies.
// `thing`: where the one unit asked about is; absent when it is not there, or is a dead monster. The second form is factored for tests.
struct Glance { bool read = false; uint64_t living = 0; std::optional<CollisionWorld::Position> thing; };
Glance GlanceRound(uint32_t playerId, uint8_t thingType, uint32_t thingId);
Glance GlancePlayer(uintptr_t player, uint32_t playerId, uint8_t thingType, uint32_t thingId);
// The kill quests' bosses listed and marked with the quest sound; on by default (a tester,
// 2026-12-06). docs/quest-bosses.md
bool QuestBossesListed();
void SetQuestBossesListed(bool on);
// Listed from the spawn before the boss's unit was ever loaded (off: once perceived).
bool QuestBossesEverywhere();
void SetQuestBossesEverywhere(bool on);
// Ids of the monsters every Read since the last call found dying or dead.
std::vector<uint32_t> TakeDeadMonsters();
// Those the last Read alone found, not taken away: none when it failed.
std::vector<uint32_t> LastDeadMonsters();
// The monster corpses a skill can take that the last Read found in the player's
// room and its neighbours (a tester, 2026-10-14), whatever the class, as a Barbarian
// and a Warlock have corpse skills too; none when the rule could not be verified.
struct UsableCorpses {
	bool skillReady = false; // the rattle and the count: a class whose corpse skill can take one now
	uint32_t playerId = 0;
	uint64_t readMs = 0; // when, as GetTickCount64 counts: a failed read leaves the last one
	CollisionWorld::Position player;
	std::vector<CollisionWorld::Position> corpses;
	std::vector<uint32_t> ids; // the unit id of each of `corpses`
};
UsableCorpses LastUsableCorpses();
// A Necromancer always; a Warlock while one of the player's demons is hurt, as Engorge
// heals them and the game offers a corpse only then (bfbeast, 2026-12-13).
bool CorpseSkillReady(uint32_t playerClass, uint32_t playerId, const std::vector<NativePets::Pet>& pets);
// The player's charstats.txt row (7 the Warlock) as the last Read found it; nothing before one.
std::optional<uint32_t> LastPlayerClass();
// What a read may say of players: their corpses, the living, and the first party roster entry, zero to skip
// distant party members.
struct People { bool corpses = true, players = true; uintptr_t roster = 0; };
// Factored for tests over constructed native memory.
bool ReadPlayer(uintptr_t player, uintptr_t tables, uint32_t playerId, uint64_t session, std::vector<EntityModel::Entity>& output,
	const Reach& reach = {}, const People& people = {});
// Every party roster entry with the corpse ids the client lists for it; false
// when unreadable or unverified. The second form is factored for tests.
bool ReadRosterCorpses(uint32_t playerId, std::vector<CorpseMemory::Owner>& owners);
bool ReadRosterCorpses(uintptr_t head, uint32_t playerId, std::vector<CorpseMemory::Owner>& owners);
// The other living players whose units are loaded anywhere on `level`, where the player is: where each
// stands now, which the roster knows only past 50 subtiles. False when the player is not there or
// cannot be read. The second form is factored for tests.
bool ReadPlayersHere(uint32_t playerId, int level, std::vector<EntityModel::Entity>& players);
bool ReadPlayersHere(uintptr_t player, uint32_t playerId, int level, std::vector<EntityModel::Entity>& players);
// Every roster entry's town portal ids, readable ones only; false when none or unverified (docs/portals.md).
bool ReadRosterPortals(std::vector<EntityModel::RosterPortals>& roster);
bool ReadRosterPortals(uintptr_t head, std::vector<EntityModel::RosterPortals>& roster);
// The current level's room layout around the verified local player, for the
// terrain overview; `neighbours` also reads the bordering rooms of other levels.
bool ReadLayout(uint32_t playerId, bool neighbours, NativeLevelExits::Layout& layout);
// The game's own localized name of a level id; empty when the table is unreadable.
std::string LevelName(uint32_t levelId);
// The NPC presets of the town last read, " row x count" each, for the survey's log.
std::string TownPresets();
// TownNpcs::MarkersGone of the town last read.
std::vector<uint64_t> GoneTownNpcs();
// A game string key in the language being played, cleaned as entity names are.
std::string KeyText(std::string_view key);
// The patch tripwire: how many objects.txt rows the container predicate selects
// live, against EntityLayout::ContainerRowCount from the offline derivation.
bool CountContainerRows(size_t& rows, size_t& total);
bool CountContainerRowsAt(uintptr_t tables, size_t& rows, size_t& total);
}
