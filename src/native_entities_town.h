#pragma once
#include "entity_model.h"
#include "native_entities_reads.h"
#include "town_npcs.h"
#include <cstdint>
#include <vector>

// The townsfolk a town's presets and markers place, listed from anywhere in it. The rules are in town_npcs.h
// and npc_spawn_rules.h; docs/entity-scan.md#town-npcs
namespace D2RAccess::NativeEntities {
// The player is on this level in this game: some townsfolk leave once the player has been somewhere.
void NoteGameLevel(uint64_t session, uint32_t level);
// In a town, every NPC its presets place once is listed from anywhere in it,
// rooms not built yet included. `around` are the player's room and its
// neighbours: other loaded rooms may lack units still there (docs/entity-scan.md#town-npcs).
// `shared`: other players are in the game.
void AddTownNpcs(uintptr_t room, uintptr_t level, const std::vector<uintptr_t>& around, const Tables& tables,
	const std::vector<TownNpcs::Live>& liveNpcs, uint64_t session, bool shared, std::vector<EntityModel::Entity>& entities);
}
