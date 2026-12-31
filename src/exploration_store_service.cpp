#include "exploration_store_service.h"
#include "terrain_service.h"

#include "async_log.h"
#include "explored_rooms.h"
#include "known_ground_service.h"
#include "native_automap.h"
#include "native_drlg.h"
#include "native_world.h"
#include "navigation_policy.h"
#include "process_lifetime.h"
#include "game_session.h"

#include <algorithm>
#include <filesystem>
#include <mutex>
#include <string>

namespace D2RAccess::ExplorationStore {
namespace {
std::mutex g_mutex;
ExploredRooms::Memory g_explored;
// The store worker owns archive I/O; gameplay only submits room snapshots.
std::filesystem::path g_directory;
// Explicit Unregister stops/flushes the store; forced process exit must not
// run its joining destructor under the Windows loader lock.
ProcessLifetime<ExploredStore::Store> g_storeOwner;
ExploredStore::Store& g_store = g_storeOwner.Get();
std::map<uint32_t, ExploredStore::Key> g_keys;
// Fixed places found per map; stored ones join when the level's record loads.
std::map<ExploredStore::Key, std::vector<ExploredStore::Place>> g_places;
// Quest objects seen gone this run: the archive only adds places, so a level loaded again keeps them out.
std::map<ExploredStore::Key, std::vector<uint64_t>> g_gonePlaces;
uint32_t g_loadedLevel = 0;

// The tiles the automap can draw in every room the game has streamed, by level then
// room identity, kept after the room unloads. Cleared with the exploration memory.
std::map<uint32_t, std::map<uint64_t, std::vector<AutomapCells::Point>>> g_drawable;
// The rooms the game's automap had drawn when the player forgot a level (Shift+O), by level.
// The automap cannot be undrawn, so those rooms stop counting as charted and are explored again
// only by standing in them (a tester, 2026-11-30: the scanner kept its explored list and h found
// nothing unexplored after the forget). The automap starts blank in a new game, so is this.
std::map<uint32_t, std::set<uint64_t>> g_unchartedByForget;

// Caller holds g_mutex. Drops from `charted` the rooms the player's forget hid and not stood in since.
void HideForgottenLocked(uint32_t level, std::vector<NativeRooms::Room>& charted) {
	const auto hidden = g_unchartedByForget.find(level);
	if (hidden == g_unchartedByForget.end()) return;
	std::erase_if(charted, [&](const NativeRooms::Room& room) {
		return hidden->second.contains(room.id) && !g_explored.Visited(level, room.tileX, room.tileY);
	});
}

// Caller holds g_mutex. Records the drawable tiles of each streamed room not yet measured.
void RecordDrawableLocked() {
	for (const uintptr_t room : NativeWorld::LoadedRooms()) {
		const auto unmeasured = [](const NativeAutomap::RoomTiles& found) {
			const auto level = g_drawable.find(found.level);
			return level == g_drawable.end() || !level->second.contains(NativeRooms::Identity(found.tileX, found.tileY));
		};
		if (auto found = NativeAutomap::DrawableTiles(room, unmeasured)) {
			g_explored.SetDrawable(found->level, found->tileX, found->tileY, static_cast<uint32_t>(found->tiles.size()));
			g_drawable[found->level].emplace(NativeRooms::Identity(found->tileX, found->tileY), std::move(found->tiles));
		}
	}
}
// Caller holds g_mutex.
void SaveAllLocked(const D2RL::PluginContext* context) {
	if ((!g_explored.Dirty() && g_places.empty()) || g_directory.empty()) return;
	std::vector<ExploredStore::Update> updates;
	for (const auto& [level, key] : g_keys) {
		const auto places = g_places.find(key);
		updates.push_back({key, g_explored.Snapshot(level), places == g_places.end() ? std::vector<ExploredStore::Place>{} : places->second});
	}
	g_store.Submit(std::move(updates));
	if (g_store.Failed()) AsyncLog::Warn(context, "[terrain] exploration archive unavailable; pending changes will retry.");
}
// Caller holds g_mutex. Loads the level's file once per visit; the seed can
// take a few polls to become readable, so an unavailable seed retries.
void LoadLevelLocked(const D2RL::PluginContext* context, const NativeLevelExits::Layout& native) {
	if (g_loadedLevel == native.level || g_directory.empty()) return;
	const uint32_t seed = NativeDrlg::MapSeed(NativeWorld::PlayerRoom(), static_cast<int>(native.level));
	if (!seed) return;
	const ExploredStore::Key key{seed, native.level, ExploredStore::LayoutDigest(native.rooms)};
	g_keys[native.level] = key;
	if (!g_store.Ready()) return; // archive loading and legacy migration never block this tick
	std::vector<ExploredStore::Place> stored;
	const bool loaded = g_store.Load(key, g_explored, &stored);
	auto& places = g_places[key];
	ExploredStore::MergePlaces(stored, places); // found this game is newer than the disk
	places = std::move(stored);
	if (const auto gone = g_gonePlaces.find(key); gone != g_gonePlaces.end())
		std::erase_if(places, [&](const auto& place) { return std::ranges::find(gone->second, place.identity) != gone->second.end(); });
	g_loadedLevel = native.level;
	AsyncLog::InfoF(context, "[terrain] level=%u seed=%08X rooms=%zu %s %s: seen=%zu visited=%zu places=%zu", native.level, seed,
		native.rooms.size(), loaded ? "loaded" : "new", ExploredStore::ArchiveFile(g_directory).filename().string().c_str(),
		g_explored.Count(native.level), g_explored.VisitedCount(native.level), places.size());
}
// Caller holds g_mutex. The key of the loaded record for `level`, when the
// player is there and `rooms` are that record's layout.
const ExploredStore::Key* LoadedKey(int level, const std::vector<NativeRooms::Room>& rooms) {
	if (level <= 0 || g_loadedLevel != static_cast<uint32_t>(level) || GameSession::Now().level != level || rooms.empty()) return nullptr;
	const auto key = g_keys.find(static_cast<uint32_t>(level));
	if (key == g_keys.end()) return nullptr;
	std::vector<NativeLevelExits::LevelRoom> layout;
	layout.reserve(rooms.size());
	for (const auto& room : rooms)
		layout.push_back({{room.tileX, room.tileY, room.tileWidth, room.tileHeight}, false});
	return ExploredStore::LayoutDigest(layout) == key->second.digest ? &key->second : nullptr;
}
// VisitedRooms with g_mutex already held.
std::vector<NativeRooms::Room> VisitedRoomsLocked(int level, const std::vector<NativeRooms::Room>& rooms) {
	std::vector<NativeRooms::Room> visited;
	if (!LoadedKey(level, rooms)) return visited;
	for (const auto& room : rooms)
		if (g_explored.Visited(static_cast<uint32_t>(level), room.tileX, room.tileY)) visited.push_back(room);
	return visited;
}
}

void Start(std::filesystem::path directory) {
	g_directory = std::move(directory);
	(void)g_store.Start(g_directory);
}

void Shutdown(const D2RL::PluginContext* context) {
	{
		std::lock_guard lock(g_mutex);
		SaveAllLocked(context);
	}
	g_store.Stop(); // final worker write before the plugin context goes away
	if (g_store.Failed()) AsyncLog::Warn(context, "[terrain] exploration archive write failed; legacy and last good archive remain intact.");
	g_storeOwner.Reset(); // archive cache is released during normal unload, not DLL detach
	NewGame();
	std::lock_guard lock(g_mutex);
	g_loadedLevel = 0;
}

void LeaveLevel(const D2RL::PluginContext* context) {
	std::lock_guard lock(g_mutex);
	SaveAllLocked(context);
	g_loadedLevel = 0;
}

void NewGame() {
	std::lock_guard lock(g_mutex);
	g_explored.Forget();
	g_keys.clear();
	g_places.clear();
	g_drawable.clear();
	g_unchartedByForget.clear();
}

void SaveAll(const D2RL::PluginContext* context) {
	std::lock_guard lock(g_mutex);
	SaveAllLocked(context);
}

void LoadLevel(const D2RL::PluginContext* context, const NativeLevelExits::Layout& native) {
	std::lock_guard lock(g_mutex);
	LoadLevelLocked(context, native);
}

void Mark(uint32_t level, int tileX, int tileY) {
	std::lock_guard lock(g_mutex);
	g_explored.Mark(level, tileX, tileY);
}

bool Visit(uint32_t level, int tileX, int tileY) {
	std::lock_guard lock(g_mutex);
	return g_explored.Visit(level, tileX, tileY);
}

bool SetFloor(uint32_t level, int tileX, int tileY, ExploredRooms::Floor floor) {
	std::lock_guard lock(g_mutex);
	return g_explored.SetFloor(level, tileX, tileY, floor);
}

size_t Count(uint32_t level) {
	std::lock_guard lock(g_mutex);
	return g_explored.Count(level);
}

size_t VisitedCount(uint32_t level) {
	std::lock_guard lock(g_mutex);
	return g_explored.VisitedCount(level);
}

void RecordDrawable() {
	std::lock_guard lock(g_mutex);
	RecordDrawableLocked();
}

DrawableRooms Measured(uint32_t level) {
	std::lock_guard lock(g_mutex);
	const auto found = g_drawable.find(level);
	return found == g_drawable.end() ? DrawableRooms{} : found->second;
}

size_t Drawable(uint32_t level, int tileX, int tileY) {
	std::lock_guard lock(g_mutex);
	return g_explored.Drawable(level, tileX, tileY);
}

void HideForgotten(uint32_t level, std::vector<NativeRooms::Room>& charted) {
	std::lock_guard lock(g_mutex);
	HideForgottenLocked(level, charted);
}

std::set<uint64_t> Hidden(uint32_t level) {
	std::lock_guard lock(g_mutex);
	const auto found = g_unchartedByForget.find(level);
	return found == g_unchartedByForget.end() ? std::set<uint64_t>{} : found->second;
}

size_t Forget(uint32_t level, const std::vector<NativeRooms::Room>& charted) {
	std::lock_guard lock(g_mutex);
	// What the automap has drawn here stops counting as explored, along with this memory.
	auto& hidden = g_unchartedByForget[level];
	for (const auto& room : charted) hidden.insert(room.id);
	g_explored.Forget(level);
	g_drawable.erase(level);
	if (const auto key = g_keys.find(level); key != g_keys.end()) g_store.Forget(key->second);
	return hidden.size();
}

void WithPlaces(int level, const std::vector<NativeRooms::Room>& rooms,
	const std::function<void(std::vector<ExploredStore::Place>&, std::vector<uint64_t>&)>& edit) {
	std::lock_guard lock(g_mutex);
	if (const auto* key = LoadedKey(level, rooms)) edit(g_places[*key], g_gonePlaces[*key]);
}

std::map<uint32_t, std::vector<ExploredStore::Place>> AllPlaces(uint32_t seed) {
	std::lock_guard lock(g_mutex);
	auto stored = g_store.AllKnownPlaces(seed);
	for (const auto& [key, places] : g_places) if (key.seed == seed) ExploredStore::MergePlaces(stored[key.level], places);
	return stored;
}
}

namespace D2RAccess::TerrainService {
using namespace ExplorationStore;

bool Visited(int level, int tileX, int tileY) {
	std::lock_guard lock(g_mutex);
	return g_explored.Visited(static_cast<uint32_t>(level), tileX, tileY);
}

bool Known(int level) {
	std::lock_guard lock(g_mutex);
	return g_explored.Known(static_cast<uint32_t>(level));
}

std::vector<NativeRooms::Room> VisitedRooms(int level, const std::vector<NativeRooms::Room>& rooms) {
	std::lock_guard lock(g_mutex);
	return VisitedRoomsLocked(level, rooms);
}

std::vector<NativeRooms::Room> FloorlessRooms(int level, const std::vector<NativeRooms::Room>& rooms) {
	std::lock_guard lock(g_mutex);
	std::vector<NativeRooms::Room> floorless;
	if (!LoadedKey(level, rooms)) return floorless;
	std::ranges::copy_if(rooms, std::back_inserter(floorless), [level](const auto& room) {
		return g_explored.Floorless(static_cast<uint32_t>(level), room.tileX, room.tileY); });
	return floorless;
}

OwnGround OwnExploredRooms(int level, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player) {
	auto charted = NativeAutomap::RevealedRooms(rooms);
	std::lock_guard lock(g_mutex);
	if (charted) HideForgottenLocked(static_cast<uint32_t>(level), *charted);
	return {NavigationPolicy::Explored(VisitedRoomsLocked(level, rooms), charted ? &*charted : nullptr, rooms, player),
		charted && LoadedKey(level, rooms)};
}

std::vector<NativeRooms::Room> ExploredRooms(int level, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player) {
	const auto friends = KnownGroundService::FriendRooms(level, rooms);
	return NavigationPolicy::Explored(OwnExploredRooms(level, rooms, player).rooms, &friends, rooms, player);
}
}
