#pragma once

#include "entity_model.h"
#include "level_route.h"
#include "level_view.h"
#include "native_rooms.h"
#include "pad_links.h"
#include "play_lifecycle.h"
#include "collision_world.h"
#include "room_graph.h"
#include "walk_obstacles.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// What the game has shown of the levels walked this game: their floor, their teleport pads, what walks
// were refused, and the searches made over all that. Walks plan on it, and so do the scanner, the route description,
// the detours and the pads' sounds. It moves nothing. UI thread only.
namespace D2RAccess::LevelMemory {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
void Reset();

// ---- for a service that has read the world itself ----

// For each of `things`, whether the game has shown that it cannot be got to on
// foot from where `world` has the player (level_route.h, Reach): the walk's own
// test, here for the scanner's filter. All false when the level's map is not kept.
std::vector<bool> CutOff(const CollisionWorld::World& world, const std::vector<const EntityModel::Entity*>& things);
// The teleport pads among `entities`, read in the level `world` is of, are kept
// with that level's map, to work out where each leads (pad_links.h).
void NotePads(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities);
// Whether the teleport pad `pad` leads where the player has stood (Pads::Leads).
LevelRoute::Destination PadLeads(const CollisionWorld::World& world, const EntityModel::Entity& pad);
// For each of `rooms` (scanner room entries), the steps of the way to it on foot
// and through the teleport pads; -1 when unknown, and all of them in a level
// with no pad whose way is known.
std::vector<int> PadSteps(const CollisionWorld::World& world, const std::vector<const EntityModel::Entity*>& rooms);
// The shut doors among `entities` into the level's kept map, so a way passes one whose cells the
// game marks as an object's, not a door's (LevelRoute::Memory::NoteDoor).
void NoteDoors(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities);
// A room got to by way of a neighbouring level: the other level, the last cell of this one before it,
// the steps of the whole way (level_detour.h) and the room.
struct RoomDetour { int via = 0; CollisionWorld::Position cell; int steps = 0; NativeRooms::Bounds room; };
// For each room of `things` (scanner room entries), its way through the neighbouring levels walked
// this game. `guess`: ground of theirs not shown yet counts as a way. docs/detours.md
std::vector<std::optional<RoomDetour>> Detours(const CollisionWorld::World& world, const std::vector<const EntityModel::Entity*>& things, bool guess);
// On the way through: from where `world` has the player, the cell to enter `level` by for the room with
// these bounds (max exclusive), and the steps to it.
std::optional<RoomDetour> DetourBack(const CollisionWorld::World& world, int level, const NativeRooms::Bounds& room);

// ---- for the walks ----

// The level's logical rooms, read again at another level or game. Null when they cannot be read.
const RoomGraph::Graph* Rooms(const Lifecycle& state);
// Those a walk in `world` may be led by: without the ones hidden from it, to whose edge it has no business.
const RoomGraph::Graph* Rooms(const Lifecycle& state, const CollisionWorld::World& world);
// The level's kept map with `world` learnt into it. A world a walk was limited in (Limit) teaches it
// nothing and gets the view it was stamped with, null once a later one took its place. So does everything
// below that is asked about a world.
const LevelRoute::Memory* Remember(const Lifecycle& state, const CollisionWorld::World& world);
// Learns `world` as read, then masks the ground `limits` names out of it and stamps it with its view of the
// map (level_view.h). False, and the world as it was, when the level's map is not kept.
bool Limit(const Lifecycle& state, CollisionWorld::World& world, const LevelRoute::View::Limits& limits, uint64_t now);
// The ground got to on foot from where the player stands, and with the pads' ways as well.
const LevelRoute::Reach* Reached(const Lifecycle& state, const CollisionWorld::World& world);
const LevelRoute::Reach* PadReached(const Lifecycle& state, const CollisionWorld::World& world);
// `border`: the target is crossed anywhere on this edge.
bool CutOff(const Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target,
	const std::optional<LevelRoute::Area>& border = std::nullopt);
// What of known ground is in the way of a walk that is not cut off: a cell of the first shut door or thing on it.
std::optional<CollisionWorld::Position> InTheWay(const Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target,
	const std::optional<LevelRoute::Area>& border = std::nullopt);
// The cells, max exclusive, on which a walk counts as at a thing, on a border or in a room; none for a room
// that is not of the level.
std::optional<NativeRooms::Bounds> GoalOf(const Lifecycle& state, const EntityModel::Entity& target,
	const std::optional<LevelRoute::Area>& border = std::nullopt);
// The ground got to on another map of the level, on foot and through the pads. Nothing of it is kept.
LevelRoute::Reach ReachOn(const Lifecycle& state, const LevelRoute::Memory& map, const CollisionWorld::World& world);
LevelRoute::Pads* PadsOf(const Lifecycle& state);
// Where the pads seen on the level lead, those that are known.
std::vector<LevelRoute::Link> Links(const Lifecycle& state);
LevelRoute::Pad PadOf(const EntityModel::Entity& entity);
void NotePads(const Lifecycle& state, const std::vector<EntityModel::Entity>& entities);
bool PadWay(const Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target, LevelRoute::Pad& pad);
std::optional<EntityModel::Entity> PadThing(const Lifecycle& state, const std::vector<EntityModel::Entity>& loaded, const LevelRoute::Pad& pad);
// The way over a kept map to a place, or to anywhere on an area's edge.
LevelRoute::Way PlanWay(const LevelRoute::Memory& memory, CollisionWorld::Position from, const LevelRoute::Area& goal, int bodyPattern);
LevelRoute::Way PlanWay(const LevelRoute::Memory& memory, CollisionWorld::Position from, CollisionWorld::Position place, int margin, int bodyPattern);

// What walks take for shut beyond the terrain (walk_obstacles.h): the monsters that never move, and the
// cells blamed for an order the game refused.
std::vector<WalkObstacles::Cell> Shut(const CollisionWorld::World& world);
void NoteImmobile(uint64_t session, int level, uint32_t id, CollisionWorld::Position at);
void ExpireRefusals(const CollisionWorld::World& world, uint64_t now);
// How many were new. `living`: WalkObstacles::Refusals::Note.
size_t NoteRefusal(const CollisionWorld::World& world, CollisionWorld::Position order, uint64_t now, const std::vector<CollisionWorld::Position>* living = nullptr);
size_t Refusals();
}
