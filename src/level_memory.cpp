#include "level_memory.h"

#include "async_log.h"
#include "generated/door_sounds.h"
#include "level_areas.h"
#include "level_detour.h"
#include "level_route.h"
#include "level_view.h"
#include "native_drlg.h"
#include "native_level_areas.h"
#include "native_world.h"
#include "play_reach.h"
#include "room_graph.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::LevelMemory {
namespace {
using EntityRadar::Entity;
using Play::HalfFootprint;
using Play::Margin;
using Play::UseReach;

const D2RL::PluginContext* g_context = nullptr;

// What a walk plans round beyond the terrain layer (walk_obstacles.h): the monsters
// that never move, and the cells a refused order is blamed on.
WalkObstacles::Immobile g_immobile;
WalkObstacles::Refusals g_refusals;
RoomGraph::Graph g_graph;
int g_graphLevel = 0;
uint64_t g_graphSession = 0;
}

const RoomGraph::Graph* Rooms(const Lifecycle& state) {
	if (g_graphLevel != state.level || g_graphSession != state.session || g_graph.Empty()) {
		std::vector<NativeRooms::Room> rooms;
		g_graph = NativeRooms::Read(NativeWorld::PlayerRoom(), rooms, state.level) ? RoomGraph::Build(rooms) : RoomGraph::Graph{};
		g_graphLevel = state.level;
		g_graphSession = state.session;
	}
	return g_graph.Empty() ? nullptr : &g_graph;
}

namespace {
// What the game has shown of the level's floor this game (level_route.h), for
// the levels walked most lately: the game keeps a room's collision only while
// the player is near, and a walk that knows only what is loaded plans again
// from nothing at every room border. Null when the level's rooms cannot be
// read or are too many cells to keep.
constexpr size_t RememberedLevels = 8;
// `padThings`: each pad's entity as last read, to walk to when it is not loaded.
struct Remembered { int level = 0; uint64_t used = 0; LevelRoute::Memory memory; LevelRoute::Pads pads; std::vector<Entity> padThings; };
std::vector<Remembered> g_remembered;
uint64_t g_rememberedSession = 0, g_rememberedClock = 0;
LevelRoute::Plan g_plan;
// The map as a walk held to known ground has it (known_ground.h), for the worlds stamped with it.
LevelRoute::View g_view;
RoomGraph::Graph g_viewGraph; // the rooms not hidden in it
uint64_t g_viewGraphOf = 0;   // the view, by its stamp
}
const RoomGraph::Graph* Rooms(const Lifecycle& state, const CollisionWorld::World& world) {
	const auto* all = Rooms(state);
	if (!all || !g_view.Of(world)) return all;
	if (g_viewGraphOf != world.view) {
		auto rooms = all->rooms;
		std::erase_if(rooms, [](const auto& room) { return g_view.Hides(room.id); });
		g_viewGraph = RoomGraph::Build(rooms);
		g_viewGraphOf = world.view;
	}
	return g_viewGraph.Empty() ? nullptr : &g_viewGraph;
}
// The cells a walk takes for shut that the world as read does not: kept, so the
// remembered map learns them as such whoever read the world.
std::vector<WalkObstacles::Cell> Shut(const CollisionWorld::World& world) {
	auto cells = g_immobile.Cells(world);
	const auto refused = g_refusals.Cells(world);
	cells.insert(cells.end(), refused.begin(), refused.end());
	return cells;
}
const LevelRoute::Memory* Remember(const Lifecycle& state, const CollisionWorld::World& world) {
	if (!state.level || world.level != state.level) return nullptr;
	// Masked for a walk: it goes with its view, and teaches the level's map nothing.
	if (world.view) return g_view.Of(world);
	if (g_rememberedSession != state.session) {
		// Another game: the same level is another map.
		g_remembered.clear();
		g_plan.Clear();
		g_view.Clear();
		g_rememberedSession = state.session;
	}
	auto found = std::find_if(g_remembered.begin(), g_remembered.end(), [&](const Remembered& entry) { return entry.level == world.level; });
	if (found != g_remembered.end()) {
		// The game's list as it is now, not the graph cached when the level began:
		// a room added since would stay outside the map, and no way crosses that.
		std::vector<NativeRooms::Room> rooms;
		if (NativeRooms::Read(NativeWorld::PlayerRoom(), rooms, state.level) && found->memory.Extend(rooms))
			AsyncLog::InfoF(g_context, "[route] the map grew with the level: %zu rooms, %dx%d from %d,%d",
				rooms.size(), found->memory.Width(), found->memory.Height(), found->memory.X(), found->memory.Y());
	}
	if (found == g_remembered.end()) {
		const auto* graph = Rooms(state);
		Remembered entry{world.level};
		if (!graph || !entry.memory.Begin(state.session, world.level, graph->rooms)) return nullptr;
		if (g_remembered.size() >= RememberedLevels)
			g_remembered.erase(std::min_element(g_remembered.begin(), g_remembered.end(),
				[](const Remembered& a, const Remembered& b) { return a.used < b.used; }));
		g_remembered.push_back(std::move(entry));
		found = g_remembered.end() - 1;
	}
	found->used = ++g_rememberedClock;
	if (const auto shut = Shut(world); shut.empty()) (void)found->memory.Learn(world);
	else {
		CollisionWorld::World stamped = world;
		WalkObstacles::Stamp(stamped, shut);
		(void)found->memory.Learn(stamped);
	}
	return &found->memory;
}

bool Limit(const Lifecycle& state, CollisionWorld::World& world, const LevelRoute::View::Limits& limits, uint64_t now) {
	// The whole world is learnt first: masked, it could never be.
	const auto* memory = world.view ? nullptr : Remember(state, world);
	if (memory) g_view.Limit(*memory, world, limits, now);
	return memory != nullptr;
}

namespace {
// The maps kept of the levels the act has beside the one stood in, with what of them is loaded now.
std::vector<Remembered*> Beside(const CollisionWorld::World& world) {
	std::vector<Remembered*> beside;
	std::vector<NativeLevelAreas::Area> areas;
	if (g_rememberedSession != world.session || !NativeDrlg::Available()
		|| !NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas)) return beside;
	for (const auto& crossing : LevelAreas::Neighbours(areas, static_cast<uint32_t>(world.level)))
		for (auto& entry : g_remembered)
			if (entry.level == static_cast<int>(crossing.level)) {
				(void)entry.memory.LearnBeside(world);
				beside.push_back(&entry);
			}
	return beside;
}

// The searches over two levels made from where the player stands, kept while nothing they were made
// from changes: each is a search of both levels, asked for at every key of the scanner.
struct Searched {
	uint64_t session = 0, here = 0, there = 0;
	int level = 0, neighbour = 0, x = 0, y = 0, pattern = 0;
	LevelRoute::Detours::Goal goal = LevelRoute::Detours::Goal::Here;
	bool guess = false;
	bool operator==(const Searched&) const = default;
};
std::vector<std::pair<Searched, LevelRoute::Detours>> g_searched;
const LevelRoute::Detours& WaysThrough(const LevelRoute::Memory& memory, const LevelRoute::Memory& neighbour,
	LevelRoute::Detours::Goal goal, const CollisionWorld::World& world, bool guess) {
	const Searched key{memory.Session(), memory.Revision(), neighbour.Revision(), memory.Level(), neighbour.Level(),
		static_cast<int>(std::lround(world.player.x)), static_cast<int>(std::lround(world.player.y)), world.bodyPattern, goal, guess};
	std::erase_if(g_searched, [&](const auto& entry) {
		const auto& old = entry.first;
		return old.session != key.session || old.level != key.level || old.here != key.here || old.x != key.x || old.y != key.y
			|| (old.neighbour == key.neighbour && old.there != key.there);
	});
	const auto known = std::find_if(g_searched.begin(), g_searched.end(), [&](const auto& entry) { return entry.first == key; });
	if (known != g_searched.end()) return known->second;
	g_searched.emplace_back(key, LevelRoute::Detours(memory, neighbour, goal, world.player, world.bodyPattern, guess));
	return g_searched.back().second;
}

// The teleport pads seen in a level whose map is kept, and where each leads
// (pad_links.h), for as long as the map. Null when the map is not kept.
Remembered* Kept(const Lifecycle& state) {
	if (g_rememberedSession != state.session) return nullptr;
	const auto found = std::find_if(g_remembered.begin(), g_remembered.end(), [&](const Remembered& entry) { return entry.level == state.level; });
	return found == g_remembered.end() ? nullptr : &*found;
}
}
LevelRoute::Pads* PadsOf(const Lifecycle& state) {
	auto* kept = Kept(state);
	return kept ? &kept->pads : nullptr;
}
std::vector<LevelRoute::Link> Links(const Lifecycle& state) {
	const auto* pads = PadsOf(state);
	const auto* graph = pads && !pads->All().empty() ? Rooms(state) : nullptr;
	return graph ? pads->Links(graph->rooms) : std::vector<LevelRoute::Link>{};
}
LevelRoute::Pad PadOf(const Entity& entity) {
	return {static_cast<int>(std::lround(entity.position.x)), static_cast<int>(std::lround(entity.position.y)), entity.padClass};
}
// The pads among things just read are kept with the level's map.
void NotePads(const Lifecycle& state, const std::vector<Entity>& entities) {
	auto* kept = Kept(state);
	if (!kept) return;
	auto* pads = &kept->pads;
	bool added = false;
	for (const auto& entity : entities) {
		if (!entity.padClass || entity.unit == Entity::NoUnit) continue;
		added = pads->Note(PadOf(entity)) || added;
		const auto known = std::find_if(kept->padThings.begin(), kept->padThings.end(), [&](const Entity& thing) { return PadOf(thing) == PadOf(entity); });
		if (known == kept->padThings.end()) kept->padThings.push_back(entity);
		else *known = entity;
	}
	if (!added) return;
	const auto* graph = Rooms(state);
	const auto links = graph ? pads->Links(graph->rooms) : std::vector<LevelRoute::Link>{};
	AsyncLog::InfoF(g_context, "[keyboard] pads: level %d, %zu known, %zu with a destination, %zu of them seen used", state.level,
		pads->All().size(), links.size(), static_cast<size_t>(std::count_if(links.begin(), links.end(), [](const auto& link) { return link.seen; })));
}

namespace {
// Whether the game has shown that a thing cannot be got to on foot from where
// the player stands (LevelRoute::Reach). The ground reached is found again only
// when the map changes or the player is on other ground, as past a teleport
// pad: it is a search of the whole level.
LevelRoute::Reach g_reach;
LevelRoute::Reach g_viewReach; // the same for a walk's view: the scanner goes on asking for the whole map's
}
const LevelRoute::Reach* Reached(const Lifecycle& state, const CollisionWorld::World& world) {
	const auto* memory = Remember(state, world);
	if (!memory) return nullptr;
	auto& reach = world.view ? g_viewReach : g_reach;
	if (!reach.Holds(*memory, world.player, world.bodyPattern)) reach = LevelRoute::Reach(*memory, world.player, world.bodyPattern);
	return &reach;
}

namespace {
bool CutOff(const LevelRoute::Reach& reach, const Lifecycle& state, const Entity& target,
	const std::optional<LevelRoute::Area>& border = std::nullopt) {
	const auto goal = GoalOf(state, target, border);
	return goal && reach.Within(*goal) == LevelRoute::Reach::Answer::CutOff;
}
}
std::optional<NativeRooms::Bounds> GoalOf(const Lifecycle& state, const Entity& target, const std::optional<LevelRoute::Area>& border) {
	if (border) return NativeRooms::Bounds{border->minX, border->minY, border->maxX + 1, border->maxY + 1};
	if (target.kind == EntityRadar::Kind::Room) {
		// A room is walked into, not up to: any of its ground will do.
		const auto* graph = Rooms(state);
		if (!graph) return std::nullopt;
		const auto room = std::find_if(graph->rooms.begin(), graph->rooms.end(), [&](const auto& known) { return known.id == target.placeId; });
		return room == graph->rooms.end() ? std::nullopt : std::optional(NativeRooms::Subtiles(*room));
	}
	// As near as a walk counts as there (Walk: UseReach and half the footprint),
	// which is wider than the margin a route is planned to: stairs set into a
	// wall have no place for the body beside them, and are walked up to all the same.
	const int within = std::max(Margin(target), static_cast<int>(std::ceil(UseReach + HalfFootprint(target))));
	const int x = static_cast<int>(std::lround(target.position.x)), y = static_cast<int>(std::lround(target.position.y));
	return NativeRooms::Bounds{x - within, y - within, x + within + 1, y + within + 1};
}
bool CutOff(const Lifecycle& state, const CollisionWorld::World& world, const Entity& target, const std::optional<LevelRoute::Area>& border) {
	const auto* reach = Reached(state, world);
	return reach && CutOff(*reach, state, target, border);
}
std::optional<CollisionWorld::Position> InTheWay(const Lifecycle& state, const CollisionWorld::World& world, const Entity& target,
	const std::optional<LevelRoute::Area>& border) {
	const auto* map = Remember(state, world);
	const auto goal = GoalOf(state, target, border);
	if (!map || !goal) return std::nullopt;
	return LevelRoute::InTheWay(*map, world.player, {goal->minX, goal->minY, goal->maxX - 1, goal->maxY - 1}, world.bodyPattern);
}

namespace {
// A pad is used from as near as the act key uses one (UseSteps); a pad has no footprint.
const int PadWithin = static_cast<int>(std::ceil(UseReach));
// The ground got to through the teleport pads as well (LevelRoute::Reach with
// the pads' links), searched only in a level with a pad whose way is known, and
// asked only of what walking alone does not get to. 2026-10-02, the Arcane
// Sanctuary: H said "Nothing left to explore here" fourteen times with fourteen
// rooms not explored, every one of them past a pad.
LevelRoute::Reach g_padReach, g_viewPadReach;
}
const LevelRoute::Reach* PadReached(const Lifecycle& state, const CollisionWorld::World& world) {
	const auto* memory = Remember(state, world);
	auto* pads = PadsOf(state);
	if (!memory || !pads || pads->All().empty()) return nullptr;
	auto& reach = world.view ? g_viewPadReach : g_padReach;
	if (!reach.Holds(*memory, world.player, world.bodyPattern, pads->Revision())) {
		const auto links = Links(state);
		if (links.empty()) return nullptr;
		reach = LevelRoute::Reach(*memory, world.player, world.bodyPattern, links, PadWithin, pads->Revision());
	}
	return &reach;
}
LevelRoute::Reach ReachOn(const Lifecycle& state, const LevelRoute::Memory& map, const CollisionWorld::World& world) {
	const auto* pads = PadsOf(state);
	return LevelRoute::Reach(map, world.player, world.bodyPattern, Links(state), PadWithin, pads ? pads->Revision() : 0);
}

namespace {
// A thing got to through the pads, and the pad to use first on the way. False
// as well when walking alone gets to it: then no pad is wanted.
bool PadWayFrom(const LevelRoute::Reach& reach, const Lifecycle& state, const Entity& target, LevelRoute::Pad& pad) {
	if (target.kind == EntityRadar::Kind::Room) {
		const auto* graph = Rooms(state);
		if (!graph) return false;
		const auto room = std::find_if(graph->rooms.begin(), graph->rooms.end(), [&](const auto& known) { return known.id == target.placeId; });
		return room != graph->rooms.end() && reach.ViaWithin(NativeRooms::Subtiles(*room), pad);
	}
	// As near as a walk counts as there, as CutOff has it.
	const int within = std::max(Margin(target), static_cast<int>(std::ceil(UseReach + HalfFootprint(target))));
	return reach.Via(target.position, within, pad);
}
}
bool PadWay(const Lifecycle& state, const CollisionWorld::World& world, const Entity& target, LevelRoute::Pad& pad) {
	const auto* reach = PadReached(state, world);
	return reach && PadWayFrom(*reach, state, target, pad);
}
// The pad to walk to: as loaded now, else as last read.
std::optional<Entity> PadThing(const Lifecycle& state, const std::vector<Entity>& loaded, const LevelRoute::Pad& pad) {
	for (const auto& entity : loaded)
		if (entity.padClass && entity.unit != Entity::NoUnit && PadOf(entity) == pad) return entity;
	if (const auto* kept = Kept(state))
		for (const auto& thing : kept->padThings)
			if (PadOf(thing) == pad) return thing;
	return std::nullopt;
}

std::vector<bool> CutOff(const CollisionWorld::World& world, const std::vector<const EntityRadar::Entity*>& things) {
	std::vector<bool> cut(things.size(), false);
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	const auto* reach = Reached(state, world);
	if (!reach) return cut;
	// What walking alone does not get to is cut off only when the pads do not
	// get to it either; the search through them is made only then.
	const LevelRoute::Reach* pads = nullptr;
	bool looked = false;
	for (size_t i = 0; i < things.size(); ++i) {
		if (!CutOff(*reach, state, *things[i])) continue;
		if (!looked) { pads = PadReached(state, world); looked = true; }
		LevelRoute::Pad pad;
		cut[i] = !pads || !PadWayFrom(*pads, state, *things[i], pad);
	}
	return cut;
}

void NotePads(const CollisionWorld::World& world, const std::vector<EntityRadar::Entity>& entities) {
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	NotePads(state, entities);
}

LevelRoute::Destination PadLeads(const CollisionWorld::World& world, const EntityRadar::Entity& pad) {
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	const auto* pads = pad.padClass ? PadsOf(state) : nullptr;
	const auto* graph = pads ? Rooms(state) : nullptr;
	return graph ? pads->Leads(PadOf(pad), graph->rooms) : LevelRoute::Destination::Unknown;
}

std::vector<int> PadSteps(const CollisionWorld::World& world, const std::vector<const EntityRadar::Entity*>& rooms) {
	std::vector<int> steps(rooms.size(), -1);
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	const auto* reach = rooms.empty() ? nullptr : PadReached(state, world);
	const auto* graph = reach ? Rooms(state) : nullptr;
	if (!graph) return steps;
	for (size_t i = 0; i < rooms.size(); ++i) {
		const auto room = std::find_if(graph->rooms.begin(), graph->rooms.end(), [&](const auto& known) { return known.id == rooms[i]->placeId; });
		if (room != graph->rooms.end()) (void)reach->StepsWithin(NativeRooms::Subtiles(*room), steps[i]);
	}
	return steps;
}

void NoteDoors(const CollisionWorld::World& world, const std::vector<EntityRadar::Entity>& entities) {
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	auto* kept = Kept(state);
	if (!kept) return;
	size_t noted = 0;
	for (const auto& entity : entities)
		if (entity.kind == EntityRadar::Kind::Object && entity.shutDoor != Generated::DoorSound::None
			&& kept->memory.NoteDoor(entity.position, std::max<int>(1, static_cast<int>(entity.doorSpan)))) ++noted;
	if (noted) AsyncLog::InfoF(g_context, "[route] shut doors noted on level %d: %zu", state.level, noted);
}

std::vector<std::optional<RoomDetour>> Detours(const CollisionWorld::World& world, const std::vector<const EntityRadar::Entity*>& things, bool guess) {
	std::vector<std::optional<RoomDetour>> found(things.size());
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	const auto* graph = Rooms(state);
	const auto* memory = things.empty() ? nullptr : Remember(state, world);
	if (!graph || !memory) return found;
	for (const auto* neighbour : Beside(world)) {
		const auto& ways = WaysThrough(*memory, neighbour->memory, LevelRoute::Detours::Goal::Here, world, guess);
		for (size_t i = 0; i < things.size(); ++i) {
			const auto room = std::find_if(graph->rooms.begin(), graph->rooms.end(), [&](const auto& known) { return known.id == things[i]->placeId; });
			if (room == graph->rooms.end()) continue;
			const auto way = ways.To(LevelRoute::Area::Of(*room));
			if (way && (!found[i] || way->steps < found[i]->steps)) found[i] = RoomDetour{neighbour->level, way->leave, way->steps, NativeRooms::Subtiles(*room)};
		}
	}
	return found;
}

std::optional<RoomDetour> DetourBack(const CollisionWorld::World& world, int level, const NativeRooms::Bounds& room) {
	Lifecycle state;
	state.session = world.session;
	state.level = world.level;
	const auto* memory = Remember(state, world);
	if (!memory) return std::nullopt;
	for (const auto* neighbour : Beside(world)) {
		if (neighbour->level != level) continue;
		// Over ground seen while there is such a way, as Plan has it.
		for (const bool guess : {false, true}) {
			const auto& ways = WaysThrough(*memory, neighbour->memory, LevelRoute::Detours::Goal::There, world, guess);
			if (const auto way = ways.To({room.minX, room.minY, room.maxX - 1, room.maxY - 1})) return RoomDetour{level, way->back, way->steps, room};
		}
	}
	return std::nullopt;
}

void NoteImmobile(uint64_t session, int level, uint32_t id, CollisionWorld::Position at) { g_immobile.Note(session, level, id, at); }
void ExpireRefusals(const CollisionWorld::World& world, uint64_t now) { g_refusals.Expire(world, now); }
size_t NoteRefusal(const CollisionWorld::World& world, CollisionWorld::Position order, uint64_t now, const std::vector<CollisionWorld::Position>* living) {
	const size_t added = g_refusals.Note(world, order, now, living);
	if (added) g_view.Expire();
	return added;
}
size_t Refusals() { return g_refusals.Size(); }

LevelRoute::Way PlanWay(const LevelRoute::Memory& memory, CollisionWorld::Position from, const LevelRoute::Area& goal, int bodyPattern) {
	return g_plan.From(memory, from, goal, bodyPattern);
}
LevelRoute::Way PlanWay(const LevelRoute::Memory& memory, CollisionWorld::Position from, CollisionWorld::Position place, int margin, int bodyPattern) {
	return g_plan.From(memory, from, place, margin, bodyPattern);
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Reset() {
	g_graph = {};
	g_graphLevel = 0;
	g_graphSession = 0;
	g_remembered.clear();
	g_searched.clear();
	g_rememberedSession = 0;
	g_plan.Clear();
	g_view.Clear();
	g_viewGraph = {};
	g_viewGraphOf = 0;
	g_reach = g_viewReach = g_padReach = g_viewPadReach = {};
	g_context = nullptr;
}
}
