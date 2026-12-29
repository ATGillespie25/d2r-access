#include "border_crossing.h"

#include "crossing_memory.h"
#include "level_areas.h"
#include "level_memory.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_level_exits.h"
#include "native_rooms.h"
#include "native_world.h"
#include "navigation_grid.h"
#include "pass_through.h"
#include "play_lifecycle.h"
#include "play_reach.h"
#include "zone_transitions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace D2RAccess::BorderCrossing {
namespace {
using EntityModel::Entity;
using Play::Lifecycle;
using CollisionWorld::Position;

// The crossing from area `level` into `neighbour`, when they share an edge.
std::optional<LevelAreas::Crossing> SharedEdge(const std::vector<NativeLevelAreas::Area>& areas, int level, int neighbour) {
	for (const auto& crossing : LevelAreas::Neighbours(areas, static_cast<uint32_t>(level)))
		if (crossing.level == static_cast<uint32_t>(neighbour)) return crossing;
	return std::nullopt;
}
std::optional<LevelAreas::Crossing> SharedEdge(int level, int neighbour) {
	std::vector<NativeLevelAreas::Area> areas;
	if (!NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas)) return std::nullopt;
	return SharedEdge(areas, level, neighbour);
}

int Cell(double coordinate) { return static_cast<int>(std::lround(coordinate)); }

struct Border {
	enum class Kind { None, Crossing, Unknown } kind = Kind::None;
	LevelRoute::Area edge; // of an unknown crossing: this area's last cells along the shared edge
	std::optional<Position> gate; // of the pass-through it leads into
};

// When `entity` leads into a level only passed through, the gates such ways lead to, `areas` read for them
// (docs/level-exits.md#pass-through-levels); nothing for any other exit.
std::vector<CollisionWorld::LevelExit> Gates(const Lifecycle& state, const Entity& entity, Position player,
	std::vector<NativeLevelAreas::Area>& areas) {
	if (!ZoneTransitions::Crosses(entity) || !PassThrough::Onward(entity.destinationLevel)
		|| !NativeLevelAreas::Read(NativeWorld::PlayerRoom(), areas)) return {};
	return PassThrough::Toward(state.session, state.level, areas, player);
}
std::optional<Position> GateBeyond(const Entity& entity, const std::vector<CollisionWorld::LevelExit>& gates) {
	for (const auto& gate : gates)
		if (gate.level == entity.destinationLevel) return gate.position;
	return std::nullopt;
}

// The crossing loaded now, else one seen this game (CrossingMemory); into a pass-through, the one on the way
// to its gate.
Border Locate(const Lifecycle& state, const CollisionWorld::World& world, Entity& entity) {
	if (!ZoneTransitions::Crosses(entity)) return {};
	std::vector<NativeLevelAreas::Area> areas;
	const auto toward = Gates(state, entity, world.player, areas);
	const auto gate = GateBeyond(entity, toward);
	if (NativeLevelExits::Layout layout; NativeEntities::ReadLayout(state.player, true, layout)) {
		const auto crossings = ZoneTransitions::Find(world, layout, Navigation::MaxRadius, toward);
		CrossingMemory::Note(state.session, state.level, crossings);
		if (ZoneTransitions::MoveToCrossing(entity, crossings)) return {Border::Kind::Crossing, {}, gate};
	}
	if (const auto known = CrossingMemory::Find(state.session, state.level, entity.destinationLevel, world.player, gate)) {
		entity.position = *known;
		return {Border::Kind::Crossing, {}, gate};
	}
	// A warp unit is where it is; only an edge between two areas is walked across anywhere along it.
	if (entity.unit != Entity::NoUnit) return {};
	const auto edge = gate ? SharedEdge(areas, state.level, static_cast<int>(entity.destinationLevel))
		: SharedEdge(state.level, static_cast<int>(entity.destinationLevel));
	if (!edge) return {};
	if (gate) entity.position = PassThrough::OnEdge(edge->first, edge->last, *gate);
	// The middle of the edge can fall just inside the other area: the nearest cell of this one stands for it.
	const auto* graph = LevelMemory::Rooms(state);
	if (graph && NativeRooms::Containing(graph->rooms, entity.position) == NativeRooms::None) {
		double best = std::numeric_limits<double>::infinity();
		const auto from = entity.position;
		for (const auto& room : graph->rooms) {
			const auto bounds = NativeRooms::Subtiles(room);
			const Position inside{std::clamp(from.x, static_cast<double>(bounds.minX), bounds.maxX - 1.0),
				std::clamp(from.y, static_cast<double>(bounds.minY), bounds.maxY - 1.0)};
			if (const double distance = std::hypot(inside.x - from.x, inside.y - from.y); distance < best) {
				best = distance;
				entity.position = inside;
			}
		}
	}
	return {Border::Kind::Unknown, {Cell(std::min(edge->first.x, edge->last.x)), Cell(std::min(edge->first.y, edge->last.y)),
		Cell(std::max(edge->first.x, edge->last.x)), Cell(std::max(edge->first.y, edge->last.y))}};
}

// Policy: anywhere a crossing on the shared edge would be reached from. The gap through the palisade, trees or
// cliffs lining it is seldom at its middle: Lut Gholein's gate is 40 subtiles off, past a box round the middle
// that held no floor (the user's log, 2026-10-20). Once the crossing loads (the game keeps two rooms round the
// player) the target moves to it.
LevelRoute::Area Along(const Border& border, const Entity& entity) {
	const int margin = std::max(Play::Margin(entity), static_cast<int>(std::ceil(Play::UseReach + Play::HalfFootprint(entity))));
	return {border.edge.minX - margin, border.edge.minY - margin, border.edge.maxX + margin, border.edge.maxY + margin, false};
}
}

std::optional<LevelRoute::Area> Place(uint32_t player, uint64_t session, int level, const CollisionWorld::World& world, Entity& entity) {
	Lifecycle state;
	state.ready = true;
	state.player = player;
	state.session = session;
	state.level = level;
	const auto border = Locate(state, world, entity);
	if (border.kind == Border::Kind::Unknown) return Along(border, entity);
	const auto cutOff = [&](const Entity& at) { return LevelMemory::CutOff(world, {&at}).front(); };
	if (border.kind == Border::Kind::None || !cutOff(entity)) return std::nullopt;
	// The nearest opening may lie past walls or ground not known, and another one not.
	for (const auto& crossing : CrossingMemory::All(session, level, entity.destinationLevel, world.player, border.gate)) {
		auto other = entity;
		other.position = crossing;
		if (cutOff(other)) continue;
		entity.position = crossing;
		break;
	}
	return std::nullopt;
}
}
