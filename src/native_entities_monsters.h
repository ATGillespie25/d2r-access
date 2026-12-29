#pragma once
#include "entity_model.h"
#include "monster_plate.h"
#include "native_entities_reads.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>

// Monsters and townsfolk: what a monster unit is, its name and what its plate says, and what its corpse is good for.
namespace D2RAccess::NativeEntities {
// The player's pierce of each immunity, read once for all the monsters a read finds.
using Pierce = std::array<int, MonsterPlate::Immunities.size()>;
std::optional<Pierce> PlayerPierce(uintptr_t player);
// False for what is not listed: the dead, scenery, hidden helpers, and any of the `pets`.
bool ReadMonster(uintptr_t unit, uintptr_t room, const Tables& tables, const std::optional<Pierce>& pierce,
	const std::unordered_set<uint32_t>& pets, EntityModel::Entity& entity);
// The id of a monster unit that is dying or dead.
std::optional<uint32_t> DeadMonster(uintptr_t unit);
// Whether a skill can take this monster's corpse; `tablesAddress` is the player's table bank.
bool UsableCorpse(uintptr_t unit, uintptr_t tablesAddress, const Tables& tables);
// The name of a MonStats row that can be talked to, empty for any other row.
std::string NpcName(const Tables& tables, uint32_t classId);
}
