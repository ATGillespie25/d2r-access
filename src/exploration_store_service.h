#pragma once

#include "automap_cells.h"
#include "explored_store.h"
#include "native_level_exits.h"
#include "native_rooms.h"
#include "collision_world.h"
#include <D2RLPlugin/api.h>

#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <vector>

// The exploration memory and its archive: rooms seen and stood in, what the automap can draw in them,
// the fixed places found per map, and what the player forgot. Every call takes the store's own lock.
// The rooms' readers that others use (Visited, ExploredRooms and the rest) are declared in terrain_service.h.
namespace D2RAccess::ExplorationStore {
using DrawableRooms = std::map<uint64_t, std::vector<AutomapCells::Point>>; // by room identity

// Loads the archive from `directory`.
void Start(std::filesystem::path directory);
// Writes what is left, stops the worker and drops the memory.
void Shutdown(const D2RL::PluginContext* context);
// Saves and forgets which level is loaded, so the next poll loads it again.
void LeaveLevel(const D2RL::PluginContext* context);
// A new session is a new map: what was walked in the old one is on disk.
void NewGame();
void SaveAll(const D2RL::PluginContext* context);
// Loads the level's record once per visit; an unreadable seed retries.
void LoadLevel(const D2RL::PluginContext* context, const NativeLevelExits::Layout& native);

void Mark(uint32_t level, int tileX, int tileY);  // the game keeps the room streamed
bool Visit(uint32_t level, int tileX, int tileY); // stood in; true the first time
// What the room's ground turned out to be (room_floor.h); true when it is, or is no longer, without floor.
bool SetFloor(uint32_t level, int tileX, int tileY, ExploredRooms::Floor floor);
size_t Count(uint32_t level);
size_t VisitedCount(uint32_t level);

// Records the drawable tiles of each streamed room not yet measured. Game thread only.
void RecordDrawable();
DrawableRooms Measured(uint32_t level);
size_t Drawable(uint32_t level, int tileX, int tileY); // measured in this game or an earlier one

// Drops from `charted` the rooms the player's forget hid and not stood in since.
void HideForgotten(uint32_t level, std::vector<NativeRooms::Room>& charted);
std::set<uint64_t> Hidden(uint32_t level);
// Forgets the level, here and on disk; `charted` stop counting as drawn. Returns how many rooms are hidden.
size_t Forget(uint32_t level, const std::vector<NativeRooms::Room>& charted);

// Runs `edit` on the places of the loaded record for `level`, under the lock, when the player is
// there and `rooms` are that record's layout. `gone` takes the identities that must stay dropped.
void WithPlaces(int level, const std::vector<NativeRooms::Room>& rooms,
	const std::function<void(std::vector<ExploredStore::Place>& places, std::vector<uint64_t>& gone)>& edit);
// Every level's places on the map of `seed`, stored or found this game.
std::map<uint32_t, std::vector<ExploredStore::Place>> AllPlaces(uint32_t seed);
}
