#include "map_survey_catalogue.h"
#include "map_survey_log.h"
#include "map_survey_reach.h"
#include "map_survey_service.h"

#include "async_log.h"
#include "combat_target.h"
#include "corpse_memory.h"
#include "crossing_memory.h"
#include "current_target.h"
#include "death_place_service.h"
#include "detour_service.h"
#include "doorways.h"
#include "drlg_layout.h"
#include "game_session.h"
#include "generated/level_flags.h"
#include "jump.h"
#include "known_ground_service.h"
#include "layout_check.h"
#include "level_memory.h"
#include "native_drlg.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_level_exits.h"
#include "native_rooms.h"
#include "native_world.h"
#include "navigation_mode.h"
#include "navigation_policy.h"
#include "own_drops_service.h"
#include "pass_through.h"
#include "place_service.h"
#include "play_scene.h"
#include "quest_seals.h"
#include "quest_service.h"
#include "room_catalogue.h"
#include "speech_strings.h"
#include "target_service.h"
#include "terrain_service.h"
#include "zone_transitions.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iterator>
#include <optional>
#include <utility>

namespace D2RAccess::MapSurveyService {
namespace {

using MapSurvey::Scene;
using Play::Lifecycle;

// Standing within StillDistance subtiles of the last pass, the next waits StillObserveMs:
// what is in sight changes little, and enemies and items are re-read then.
constexpr double StillDistance = 1;
constexpr uint64_t StillObserveMs = 2000;
// A pass this slow names its parts in the log, at most every SlowLogMs (the pump's own threshold and pace).
constexpr double SlowPassMs = 30;
constexpr uint64_t SlowLogMs = 5000;
int g_observedLevel = 0;
uint64_t g_observedSession = 0;
CollisionWorld::Position g_observedAt{};
uint64_t g_observedTime = 0, g_nextSlowLog = 0;

MapSurvey::Memory          g_registry;
CorpseMemory::Memory       g_corpses;
RoomCatalogue::Registry    g_rooms;
// The level's logical rooms do not change while the level instance lives, so
// the native walk happens once per instance rather than on every observation.
std::vector<NativeRooms::Room> g_roomList;
int                        g_roomLevel = 0;
uint64_t                   g_roomSession = 0;
MapSurvey::TownNpcSightings g_townNpcs;
const D2RL::PluginContext* g_context = nullptr;
bool                       g_supported = false;

bool                 g_fullAssistance = true;
std::atomic<bool>    g_townNpcsEverywhere{ true };
std::atomic<bool>    g_unexploredEverywhere{ true }; // every unexplored area, not only those at the edge
std::atomic<bool>    g_doorwaysListed{ true }; // doorways in the scanner with the doors
std::atomic<bool>    g_rememberItems{ true }; // ground items kept with their level, listed on a return
std::atomic<bool>    g_countedMonsters{ true }; // every loaded enemy listed while the quest log counts monsters left

bool Playing(const Lifecycle& state) { return state.ready && state.level != 0; }

// The game the registry's entries were seen in. The registry clears itself
// when the level changes, but a town is the same level in every game, and a
// new game hands every NPC a new unit id -- so the last game's Akara was never
// matched again, never forgotten either (she stood some 1800 subtiles outside
// the new map), and was listed beside the real one. MEASURED 2026-09-21:
// "Akara, 6 steps, to the right" and "Akara, 1835 steps, to the left".
uint64_t g_registrySession = 0;

void ForgetOtherGames(const Lifecycle& state) {
	if (state.session == g_registrySession) return;
	AsyncLog::InfoF(g_context, "[survey] game session %llu: catalogue cleared, %zu entries from the last game dropped",
		static_cast<unsigned long long>(state.session), g_registry.Entities().size());
	g_registry.Clear();
	g_corpses.Clear();
	g_townNpcs.Clear();
	g_registrySession = state.session;
}

// Rooms of the level being played, for what the automap has charted. Empty
// when they cannot be read, which leaves exploration to line of sight alone.
const std::vector<NativeRooms::Room>& CurrentRooms(int level, uint64_t session) {
	if (g_roomLevel != level || g_roomSession != session) {
		// A failed read is tried again: the player may be between levels.
		if (NativeRooms::Read(NativeWorld::PlayerRoom(), g_roomList, level)) {
			g_roomLevel = level;
			g_roomSession = session;
		}
	}
	return g_roomList;
}

bool Collect(const Lifecycle& state, const CollisionWorld::World& world, Scene& scene) {
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities, NativeEntities::Reach::Everything())) return false;
	// The map's own landmarks with no unit: the desert's cliff stairs (a tester, 2026-10-17).
	const auto mapLandmarks = PlaceService::MapLandmarks();
	entities.insert(entities.end(), mapLandmarks.begin(), mapLandmarks.end());
	// Doorways with the doors, found and routed to alike (a tester, 2026-10-22).
	if (g_doorwaysListed.load())
		for (const auto& doorway : Doorways::Find(world, entities)) entities.push_back(Doorways::Listed(doorway));
	// A shut secret door is a wall to the eye: felt as a draft, never listed (docs/secret-doors.md).
	std::erase_if(entities, [](const EntityModel::Entity& entity) { return entity.secretDoor; });
	scene = MapSurvey::Split(std::move(entities));
	return true;
}

// The rooms whose landmarks exploration has found: those stood in, those the
// automap has drawn, and the one the player stands in. A sighted player sees a
// room whole on stepping into it, not only from its middle (the user, 2026-10-14).
std::vector<NativeRooms::Room> Explored(const Lifecycle& state, const CollisionWorld::World& world) {
	return TerrainService::ExploredRooms(state.level, CurrentRooms(state.level, state.session), world.player);
}
// The room the player stands in, whose live contents are all in sight.
std::vector<NativeRooms::Room> Here(const Lifecycle& state, const CollisionWorld::World& world) {
	const auto& rooms = CurrentRooms(state.level, state.session);
	const size_t room = NativeRooms::Containing(rooms, world.player);
	return room == NativeRooms::None ? std::vector<NativeRooms::Room>{} : std::vector<NativeRooms::Room>{rooms[room]};
}

// What exploration counts as found: what came into view and anything in an
// explored room. An area border also counts where it is walked across, not
// only at the middle of the edge.
std::vector<EntityModel::Entity> Discovered(const Lifecycle& state, const CollisionWorld::World& world, const Scene& scene) {
	const auto explored = Explored(state, world);
	// A town is small and safe: its ways out and its map's landmarks are listed from anywhere in
	// it, as its NPCs are (a tester, 2026-10-14: the camp's exit was missing in a fresh multiplayer
	// game; 2026-10-24: Lut Gholein's palace entrance, whose hall is never charted from outside).
	const bool town = g_townNpcsEverywhere.load() && Generated::FindLevelFlags(state.level).town;
	const ZoneTransitions::Filter found = [&](const std::vector<EntityModel::Entity>& entities) {
		auto result = MapSurvey::Charted(world, entities, explored);
		if (town) for (const auto& entity : entities)
			if ((entity.kind == EntityModel::Kind::Exit || (entity.mapLandmark && !entity.doorway)) && std::none_of(result.begin(), result.end(),
					[&](const auto& known) { return EntityModel::SameTarget(known, entity); })) result.push_back(entity);
		return result;
	};
	NativeLevelExits::Layout layout;
	if (std::none_of(scene.landmarks.begin(), scene.landmarks.end(), ZoneTransitions::Crosses)
		|| !NativeEntities::ReadLayout(state.player, true, layout)) return found(scene.landmarks);
	const auto crossings = ZoneTransitions::Find(world, layout, Navigation::MaxRadius);
	CrossingMemory::Note(state.session, state.level, crossings);
	return ZoneTransitions::FoundAtCrossings(scene.landmarks, crossings, found);
}

// Enemies are never charted: in range and in sight right now, or in the room the
// player stands in, or all loaded with full assistance.
// While the quest log counts monsters left on this level, all loaded enemies too (docs/entity-scan.md#counted-monsters-2026-11-16).
int CountedLevel() { return g_countedMonsters ? QuestService::CountedLevel() : 0; }

std::vector<EntityModel::Entity> Enemies(const CollisionWorld::World& world, const Scene& scene, const std::vector<NativeRooms::Room>& here, int level) {
	const int counted = CountedLevel();
	static std::atomic<int> logged{0};
	if (counted && counted == level && logged.exchange(counted) != counted)
		AsyncLog::InfoF(g_context, "[survey] quest counter on level %d: listing all loaded enemies", counted);
	else if (!counted) logged = 0;
	return g_fullAssistance || (counted && counted == level) ? scene.enemies : MapSurvey::Charted(world, scene.enemies, here);
}

// The town NPCs found this pass: those on charted ground and, while a town lists all its
// NPCs, every loaded one wherever it stands, so one no preset places stays listed once it
// unloads (a tester, 2026-10-25: Jerhyn, loaded on arrival, gone a few steps later).
std::vector<EntityModel::Entity> TownNpcsFound(const Lifecycle& state, const CollisionWorld::World& world, const Scene& scene) {
	auto found = MapSurvey::Charted(world, scene.townNpcs, Explored(state, world));
	if (!g_fullAssistance && !g_townNpcsEverywhere) return found;
	for (const auto& npc : scene.townNpcs)
		if (npc.id != npc.placeId) found.push_back(npc);
	return found;
}

// The current target in what this pass read. `decisive`: the player asks about it now.
void ObserveTarget(const Lifecycle& state, const CollisionWorld::World& world, const Scene& scene,
	const std::optional<std::vector<EntityModel::Entity>>& items, bool decisive) {
	TargetService::Held().Enter(state.session, state.level);
	if (!TargetService::Held().Get()) return;
	std::vector<EntityModel::Entity> things;
	for (const auto* list : {&scene.landmarks, &scene.enemies, &scene.players, &scene.corpses, &scene.townNpcs, &scene.questBosses})
		things.insert(things.end(), list->begin(), list->end());
	TargetService::Observe({GetTickCount64(), world.player, &things, items, NativeEntities::LastDeadMonsters(), decisive});
}

// Full assistance lists everything loaded. Only what was discovered is kept
// for this map's later games, in either mode.
// Enemies and items are remembered as every other thing is (the user,
// 2026-09-28: everything discovered stays), and forgotten the same way: once
// the map can see where one was and it is not there -- killed, picked up.
// An enemy is also forgotten the moment the game holds it dead, wherever it lay.
void Observe(const Lifecycle& state, const CollisionWorld::World& world, const Navigation::Grid& grid, const Scene& scene, bool decisive) {
	const auto& rooms = CurrentRooms(state.level, state.session);
	std::vector<CorpseMemory::Owner> owners;
	const bool rosterRead = NativeEntities::ReadRosterCorpses(state.player, owners);
	const auto own = std::ranges::find(owners, state.player, &CorpseMemory::Owner::id);
	DeathPlaceService::Track(state.session, NativeDrlg::MapSeed(NativeWorld::PlayerRoom(), state.level), state.level, world.player,
		rosterRead && own != owners.end() ? &own->corpses : nullptr);
	const auto discovered = Discovered(state, world, scene);
	g_townNpcs.Found(state.level, TownNpcsFound(state, world, scene));
	g_townNpcs.Forget(state.level, scene.townNpcs, NativeEntities::GoneTownNpcs(), grid);
	// Items in every loaded room, however far. The audible loot filter quiets loops only: a filtered
	// item is still listed (a tester, 2026-11-23).
	const auto itemsRead = TargetService::Items(state.player, state.session, true);
	const auto items = itemsRead.value_or(std::vector<EntityModel::Entity>{});
	if (itemsRead) OwnDropsService::Seen(items);
	std::vector<EntityModel::Entity> seen = g_fullAssistance ? scene.landmarks : discovered;
	const auto here = Here(state, world);
	const auto enemies = Enemies(world, scene, here, state.level);
	seen.insert(seen.end(), enemies.begin(), enemies.end());
	const auto found = g_fullAssistance ? items : MapSurvey::Charted(world, items, here);
	seen.insert(seen.end(), found.begin(), found.end());
	std::vector<EntityModel::Entity> present = scene.landmarks;
	present.insert(present.end(), scene.enemies.begin(), scene.enemies.end());
	present.insert(present.end(), items.begin(), items.end());
	// Items that could not be read are not gone.
	if (!itemsRead) std::ranges::copy_if(g_registry.Entities(), std::back_inserter(present), [](const auto& known) { return known.kind == EntityModel::Kind::Item; });
	g_registry.Observe(state.level, seen, grid, !g_fullAssistance, {}, &present, g_rememberItems, CountedLevel());
	g_registry.ForgetEnemies(NativeEntities::TakeDeadMonsters());
	ObserveTarget(state, world, scene, itemsRead, decisive);
	if (std::vector<EntityModel::RosterPortals> roster; g_registry.HasPortals() && NativeEntities::ReadRosterPortals(roster))
		for (const auto& drop : g_registry.DropStalePortals(roster, present))
			AsyncLog::InfoF(g_context, "[scan] portal dropped: owner=%s tracked=%u roster=%u/%u", drop.owner.c_str(), drop.id, drop.local, drop.remote);
	LevelMemory::NotePads(world, scene.landmarks);
	LevelMemory::NoteDoors(world, scene.landmarks);
	// A border is kept where it is walked across (the corridor mouth), not at the point that names it.
	// What only a friend's exploring showed is theirs: listed while this game lasts, never written down.
	auto remembered = discovered;
	const auto friends = KnownGroundService::FriendsOnly(state.level, rooms, world.player);
	const auto theirs = [&](const EntityModel::Entity& entity) { return NavigationPolicy::Contains(friends, entity.position); };
	std::erase_if(remembered, theirs);
	for (auto& entity : remembered)
		if (ZoneTransitions::Crosses(entity))
			if (const auto known = CrossingMemory::Find(state.session, state.level, entity.destinationLevel, world.player)) entity.position = *known;
	std::erase_if(remembered, theirs);
	TerrainService::RememberPlaces(state.level, rooms, remembered, world.player);
	LogTownNpcs(g_context, state, scene.townNpcs, g_townNpcs.Seen(state.level, scene.townNpcs).size());
	const auto covered = [&](CollisionWorld::Position position) { return CorpseMemory::Covered(rooms, grid, world.player, position); };
	TerrainService::ForgetGoneQuestPlaces(state.level, rooms, scene.landmarks, covered);
	g_corpses.Observe(state.level, scene.corpses, covered);
	if (rosterRead) g_corpses.Track(owners, Strings::Current().corpseOf);
}

// What is on the player's screen and not listed yet, for the jump keys: a thing that can be walked to
// and used is seen by a sighted player before exploration has charted it.
void AddOnScreen(const CollisionWorld::World& world, const Scene& scene, const std::vector<EntityModel::Entity>& items,
	std::vector<EntityModel::Entity>& listed) {
	std::vector<const EntityModel::Entity*> seen;
	for (const auto* list : {&scene.landmarks, &scene.corpses, &scene.townNpcs, &items})
		for (const auto& thing : *list)
			if (thing.unit != EntityModel::Entity::NoUnit && thing.kind != EntityModel::Kind::Exit && CombatTarget::OnScreen(world.player, thing.position)
				&& std::none_of(listed.begin(), listed.end(), [&](const auto& known) { return CurrentTarget::Same(known, thing); })) seen.push_back(&thing);
	if (seen.empty()) return;
	const Navigation::Grid grid = Navigation::Build(world, SurveyRadius, CollisionWorld::Layer::Terrain, false);
	for (const auto* thing : seen)
		if (Play::UseSteps(grid, *thing) >= 0) listed.push_back(*thing);
}

}

bool StartCatalogue(const D2RL::PluginContext* context) {
	g_context = context;
	g_supported = NativeWorld::Initialize(context) && NativeEntities::Initialize(context);
	// The level-area reader and the level bearings walk the act's DRLG
	// structures; a failed check switches them off and room memory keys on the layout alone.
	NativeDrlg::SetAvailable(g_supported && LayoutCheck::Verify(context, context->exeBase, DrlgLayout::Checks, "rooms",
		"level areas and level bearings are off; room memory falls back to the room layout alone"));
	return g_supported;
}

void EndCatalogue() {
	g_supported = false;
	g_context = nullptr;
	g_registry.Clear();
	g_corpses.Clear();
	g_townNpcs.Clear();
	g_roomList.clear();
	g_roomLevel = 0;
	g_roomSession = g_registrySession = g_observedSession = 0;
	g_observedLevel = 0;
	g_observedTime = 0;
}

bool CatalogueSupported() { return g_supported; }
bool FullAssistance() { return g_fullAssistance; }

void ApplyMode() {
	const bool fullAssistance = NavigationMode::FullAssistance();
	if (fullAssistance == g_fullAssistance) return;
	g_fullAssistance = fullAssistance;
	g_registry.Clear();
	g_observedTime = 0; // refill the cleared catalogue at once, standing still or not
}

bool CurrentSurvey(std::vector<MapSurvey::Landmark>& landmarks, bool jump) {
	ApplyMode();
	const Lifecycle state = GameSession::Now();
	if (!g_supported || !Playing(state)) return false;
	ForgetOtherGames(state);
	g_registry.Select(state.level, !g_fullAssistance, g_rememberItems, CountedLevel());
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return false;
	const Navigation::Grid grid = Navigation::Build(world, SurveyRadius, CollisionWorld::Layer::Movement, false);
	Scene scene;
	if (Collect(state, world, scene)) Observe(state, world, grid, scene, true);
	else if (jump) return false;
	g_rooms.Observe(state.level, NativeDrlg::MapSeed(NativeWorld::PlayerRoom(), state.level),
		CurrentRooms(state.level, state.session), world.player);
	std::vector<EntityModel::Entity> catalogued = g_registry.Entities(), items;
	if (jump) {
		auto present = scene.landmarks;
		if (auto read = TargetService::Items(state.player, state.session, true)) items = std::move(*read);
		else std::copy_if(catalogued.begin(), catalogued.end(), std::back_inserter(present), [](const auto& known) { return known.kind == EntityModel::Kind::Item; });
		present.insert(present.end(), items.begin(), items.end());
		MapSurvey::DropGone(catalogued, present, grid);
	}
	// Fixed places and quest objects found on this same map in an earlier game, whose
	// rooms the game has not streamed again; the live read wins where both have one.
	// A live object has no place id: a kept quest object is it when it stands on its spot.
	for (auto& place : TerrainService::KnownPlaces(state.level, CurrentRooms(state.level, state.session)))
		if (std::none_of(catalogued.begin(), catalogued.end(), [&](const auto& known) {
				return EntityModel::SameTarget(known, place) || (place.questObject && known.kind == place.kind
					&& NativeLevelExits::Identity(known.position) == place.placeId); }))
			catalogued.push_back(std::move(place));
	// Other players are listed whenever loaded, in sight or not: finding a teammate is the point.
	catalogued.insert(catalogued.end(), scene.players.begin(), scene.players.end());
	const auto townNpcs = g_townNpcs.Listed(state.level, scene.townNpcs, g_fullAssistance || g_townNpcsEverywhere);
	catalogued.insert(catalogued.end(), townNpcs.begin(), townNpcs.end());
	// A kill quest's boss is listed from its spawn, seen or not, as a town NPC is (docs/quest-bosses.md).
	catalogued.insert(catalogued.end(), scene.questBosses.begin(), scene.questBosses.end());
	// Corpses from anywhere on the level: once seen, one stays until its place is seen without it.
	const auto corpses = g_corpses.Entities(state.level);
	catalogued.insert(catalogued.end(), corpses.begin(), corpses.end());
	// Rooms are listed whether or not the game has them loaded. Exploration keeps
	// the rooms stood in and the unexplored ones at the edge of the known map.
	auto entries = g_rooms.Entries();
	const auto& levelRooms = CurrentRooms(state.level, state.session);
	const auto shown = TerrainService::ExploredRooms(state.level, levelRooms, world.player);
	const auto visited = TerrainService::VisitedRooms(state.level, levelRooms);
	// Nobody can ever go into a room without floor: it is not left to explore, whatever way is asked for.
	const auto floorless = TerrainService::FloorlessRooms(state.level, levelRooms);
	const auto among = [](const std::vector<NativeRooms::Room>& rooms, uint64_t id) { return std::ranges::find(rooms, id, &NativeRooms::Room::id) != rooms.end(); };
	std::erase_if(entries, [&](const auto& entry) { return !entry.explored && among(floorless, entry.room.id) && !among(shown, entry.room.id); });
	const auto everywhere = RoomCatalogue::Exploration(entries, visited, shown, &grid, true);
	if (!g_fullAssistance) entries = RoomCatalogue::Exploration(entries, visited, shown, &grid, g_unexploredEverywhere.load());
	const Strings::Table& strings = Strings::Current();
	auto rooms = RoomCatalogue::Entities(entries, strings.surveyRoom, strings.surveyRoomUnexplored);
	const auto left = LeaveOutShutRooms(g_context, world, rooms);
	// Most of the level's rooms never shown: then it is not a finished level's walled-in rooms.
	AddDetours(g_context, world, everywhere, rooms, left, shown.size() * 2 < levelRooms.size());
	if (auto onward = DetourService::Onward(world)) rooms.push_back(std::move(*onward));
	catalogued.insert(catalogued.end(), rooms.begin(), rooms.end());
	// An area border is measured to where it is walked across, where a walk
	// heads: the crossing loaded now, else one seen this game; into a level only
	// passed through, the one on the way to its gate (docs/level-exits.md#pass-through-levels).
	if (NativeLevelExits::Layout layout; NativeEntities::ReadLayout(state.player, true, layout)) {
		std::vector<NativeLevelAreas::Area> areas;
		const auto toward = NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas)
			? PassThrough::Toward(state.session, state.level, areas, world.player) : std::vector<CollisionWorld::LevelExit>{};
		const auto crossings = ZoneTransitions::Find(world, layout, Navigation::MaxRadius, toward);
		CrossingMemory::Note(state.session, state.level, crossings);
		for (auto& entity : catalogued) {
			if (ZoneTransitions::MoveToCrossing(entity, crossings) || !ZoneTransitions::Crosses(entity)) continue;
			const auto gate = std::find_if(toward.begin(), toward.end(), [&](const auto& way) { return way.level == entity.destinationLevel; });
			if (const auto known = CrossingMemory::Find(state.session, state.level, entity.destinationLevel, world.player,
				gate == toward.end() ? std::nullopt : std::optional(gate->position))) entity.position = *known;
		}
	}
	const auto death = DeathPlaceService::Landmarks(NativeDrlg::MapSeed(NativeWorld::PlayerRoom(), state.level), state.level, world.player, catalogued);
	catalogued.insert(catalogued.end(), death.begin(), death.end());
	if (jump) {
		AddOnScreen(world, scene, items, catalogued);
		if (state.level == QuestSeals::Level) Jump::ListOpened(catalogued, QuestSeals::OpenedOnes(state.session), strings);
	}
	landmarks = MapSurvey::Survey(world, grid, catalogued, g_fullAssistance);
	if (ReachFilter()) LeaveOutCutOff(g_context, world, landmarks);
	// The target is on the list however it was chosen: an enemy Tab took may not be charted.
	if (const auto* target = TargetService::Held().Get(); target && target->loss == CurrentTarget::Loss::None && target->placed
		&& std::none_of(landmarks.begin(), landmarks.end(), [&](const auto& listed) { return TargetService::Held().Holds(listed.entity); })) {
		auto extra = MapSurvey::Survey(world, grid, {target->entity}, g_fullAssistance);
		landmarks.insert(landmarks.end(), extra.begin(), extra.end());
		MapSurvey::Sort(landmarks);
	}
	PadWays(world, landmarks);
	return true;
}

void Keep(const Lifecycle& state, uint64_t now) {
	using Clock = std::chrono::steady_clock;
	const auto start = Clock::now();
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	const bool still = state.level == g_observedLevel && state.session == g_observedSession
		&& std::hypot(world.player.x - g_observedAt.x, world.player.y - g_observedAt.y) < StillDistance;
	if (still && now - g_observedTime < StillObserveMs) return;
	g_observedLevel = state.level;
	g_observedSession = state.session;
	g_observedAt = world.player;
	g_observedTime = now;
	ForgetOtherGames(state);
	g_registry.Select(state.level, !g_fullAssistance, g_rememberItems, CountedLevel());
	const auto read = Clock::now();
	Scene scene;
	if (!Collect(state, world, scene)) return;
	LogAreas(g_context, state);
	const auto collected = Clock::now();
	const auto grid = Navigation::Build(world, SurveyRadius, CollisionWorld::Layer::Movement, false);
	const auto built = Clock::now();
	Observe(state, world, grid, scene, false);
	// Rooms are marked explored by standing in them, so this has to keep up
	// with the player rather than wait for the next catalogue question.
	g_rooms.Observe(state.level, NativeDrlg::MapSeed(NativeWorld::PlayerRoom(), state.level),
		CurrentRooms(state.level, state.session), world.player);
	const auto done = Clock::now();
	const auto ms = [](Clock::duration span) { return std::chrono::duration<double, std::milli>(span).count(); };
	// Which part of a slow pass took the time, at most once per SlowLogMs.
	if (ms(done - start) >= SlowPassMs && now >= g_nextSlowLog) {
		g_nextSlowLog = now + SlowLogMs;
		AsyncLog::InfoF(g_context, "[survey] slow pass %.1f ms: world %.1f, entities %.1f, grid %.1f, catalogue %.1f",
			ms(done - start), ms(read - start), ms(collected - read), ms(built - collected), ms(done - built));
	}
}

bool Known(std::vector<MapSurvey::Landmark>& landmarks) {
	return CurrentSurvey(landmarks, true);
}

bool TownNpcsEverywhere() { return g_townNpcsEverywhere.load(); }
void SetTownNpcsEverywhere(bool on) { g_townNpcsEverywhere = on; }
bool RememberItems() { return g_rememberItems.load(); }
void SetRememberItems(bool on) { g_rememberItems = on; }
bool CountedMonsters() { return g_countedMonsters.load(); }
void SetCountedMonsters(bool on) { g_countedMonsters = on; }
bool DoorwaysListed() { return g_doorwaysListed.load(); }
void SetDoorwaysListed(bool on) { g_doorwaysListed = on; }
bool UnexploredEverywhere() { return g_unexploredEverywhere.load(); }
void SetUnexploredEverywhere(bool on) { g_unexploredEverywhere = on; }
}
