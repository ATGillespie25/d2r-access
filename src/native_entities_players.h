#pragma once
#include "entity_model.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The other players: their units, their corpses, and what the party roster says of those out of sight.
// `head` is always the first roster entry. docs/player-corpse-re.md, docs/portals.md
namespace D2RAccess::NativeEntities {
// A player's corpse, own or another's: its inventory's link ID names the owner,
// the same test the game's corpse pickup makes (docs/player-corpse-re.md). The
// dead owner's own unit lies on the same spot until respawn and is not one.
bool ReadPlayerCorpse(uintptr_t unit, uintptr_t room, uint32_t playerId, bool names, EntityModel::Entity& entity);
// Another living player in the game, by the character name the game stores.
bool ReadOtherPlayer(uintptr_t unit, uintptr_t room, uint32_t playerId, EntityModel::Entity& entity);
// Alone in the game the wider player walk below is skipped.
bool OthersInGame(uintptr_t head, uint32_t playerId);
// Other players anywhere in this level's loaded rooms, beyond the scan ring. The game
// places a party member from the roster only when its unit is not loaded, and the
// roster position is stale within 50 subtiles (docs/entity-units-re.md).
// `ring`: how many of `rooms`, the first ones, have had their units read already.
void ReadLoadedPlayers(std::vector<uintptr_t> rooms, size_t ring, uintptr_t level, uint32_t playerId,
	std::vector<uint32_t>& loaded, std::vector<EntityModel::Entity>& entities);
// Party members outside the loaded rooms, where the automap marks them: same
// party, same level, unit not loaded here. The server sends the position only
// beyond 50 subtiles; zero is treated as not received yet.
void ReadRoster(uintptr_t head, uint32_t playerId, uint32_t level, const std::vector<uint32_t>& loaded,
	std::vector<EntityModel::Entity>& entities);
// Whose town portal it is, as the game's label says it; empty when nobody's or unread.
std::string PortalOwner(uintptr_t data, uint32_t portalId);
}
