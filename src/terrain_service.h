#pragma once

#include "entity_model.h"
#include "collision_world.h"
#include "native_rooms.h"
#include <D2RLPlugin/api.h>
#include <functional>
#include <map>
#include <vector>

// Speaks the terrain overview on demand and records what the player walks:
// lifecycle and speech plumbing around TerrainOverview::Describe. The rooms
// seen and stood in are kept by exploration_store_service and the news of
// places by place_discovery, which define the readers declared below.
// `docs/terrain-overview.md`, `docs/exploration.md`
namespace D2RAccess::TerrainService {
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech);
void Unregister();
// True when the player has stood in the room whose rect origin is given, in
// tiles, on this level. The room announcer tags its ways out with it.
bool Visited(int level, int tileX, int tileY);
bool Known(int level); // at least one room of that level seen
// A validated snapshot of logical rooms stood in on the loaded current level.
std::vector<NativeRooms::Room> VisitedRooms(int level, const std::vector<NativeRooms::Room>& rooms);
// Those the game has shown, now or in an earlier one, to have no ground to stand on (room_floor.h): nothing to explore. The same
// snapshot. They are not explored ground, and no walk is planned by this.
std::vector<NativeRooms::Room> FloorlessRooms(int level, const std::vector<NativeRooms::Room>& rooms);
// The fixed places found on this map in any game (MapSurvey::Fixed: exits,
// waypoints, the stash), so a later game on the same map lists them from
// anywhere, before the game streams their rooms again. Empty until the
// level's record is loaded, and when `rooms` (NativeRooms::Read) are not that
// record's layout: a regenerated map starts with none. `docs/exploration.md`
std::vector<EntityModel::Entity> KnownPlaces(int level, const std::vector<NativeRooms::Room>& rooms);
// What a kept place is called wherever it is said: a way out by the area it leads to, "Den of Evil", not its sign.
std::string PlaceLabel(const EntityModel::Entity& place);
// Keeps the fixed places among `found` (what the scanner counts as
// discovered) with the record of the map `rooms` belong to.
std::map<int, std::vector<EntityModel::Entity>> MapPlaces(uint32_t seed);
void RememberPlaces(int level, const std::vector<NativeRooms::Room>& rooms, const std::vector<EntityModel::Entity>& found, CollisionWorld::Position player);
// Drops the quest objects kept here whose spot `covered` says is in view while no quest
// object of `present` stands on it: used, or freed by another player.
void ForgetGoneQuestPlaces(int level, const std::vector<NativeRooms::Room>& rooms, const std::vector<EntityModel::Entity>& present,
	const std::function<bool(CollisionWorld::Position)>& covered);
// The player's own exploration: rooms stood in, rooms the automap has drawn in, and the room holding
// `player`. `read` is false when the automap or the level's record could not be read, so that rooms are
// missing from it. Game thread only (NativeAutomap::RevealedRooms).
struct OwnGround { std::vector<NativeRooms::Room> rooms; bool read = false; };
OwnGround OwnExploredRooms(int level, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player);
// Exploration's known ground: the player's own, and what their friends explored this game
// (docs/exploration.md#friends-ground). Game thread only.
std::vector<NativeRooms::Room> ExploredRooms(int level, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player);
// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and its change.
bool PlaceAlerts();
void SetPlaceAlerts(bool enabled);
}
