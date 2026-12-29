#include "way_in.h"

#include "async_log.h"
#include "level_memory.h"
#include "level_route.h"
#include "play_scene.h"
#include "speech_strings.h"
#include "walk_leg.h"

namespace D2RAccess::WayIn {
namespace {
using EntityModel::Entity;
using Play::Distance;
using Play::Lifecycle;
using Play::Look;
using Play::Scene;
using CollisionWorld::Position;

const D2RL::PluginContext* g_context = nullptr;

// Looked for at the first look in the level, and again while the player is
// still there and nothing has been found. With nothing found the place itself
// is the way in, so a retreat always has somewhere to go.
//
// A hop within the level, a teleport pad of the Arcane Sanctuary, can put the
// player on ground the way in cannot be walked to from (2026-10-02 08:44: the
// waypoint cut off from 25378,5446, past the pads at 25385 and 25396). The
// way onto that ground is the pad hopped onto, kept the same way.
// GUESS, each of these.
constexpr double ArriveNear = 10; // what the player came through stands this near where they first stood
constexpr double HopNear = 3;     // a pad hopped onto is under the player: a thing no farther off than this
constexpr double HopFar = 20;     // farther than this between two looks is a hop, not a stride...
constexpr uint64_t HopMs = 1000;  // ...when the looks are no farther apart than this
constexpr uint32_t PlaceOnly = 0xFFFFFFFF; // the id of a way in that is a place alone: no unit has it
struct Arrival { Position at; Entity way; bool named = false; };
struct Came { uint64_t session = 0; int level = 0; Arrival entered, hopped; bool hop = false; Position last; uint64_t lastAt = 0; };
Came g_came;

// What the player came through, beside `arrival`: the nearest `kind` within `within`.
void Name(const Lifecycle& state, Arrival& arrival, EntityModel::Kind kind, double within, const char* what) {
	Scene scene;
	if (!Look(state, scene, true)) return;
	// The level left beats what merely stands near: the stairs back up, not a waypoint beside them.
	const auto back = [&](const Entity& entity) { return state.cameFrom && static_cast<int>(entity.destinationLevel) == state.cameFrom; };
	const Entity* way = nullptr;
	for (const auto& entity : scene.entities) {
		if ((entity.kind != kind && entity.kind != EntityModel::Kind::Exit) || Distance(entity.position, arrival.at) > within) continue;
		if (!way || back(entity) > back(*way)
			|| (back(entity) == back(*way) && Distance(entity.position, arrival.at) < Distance(way->position, arrival.at))) way = &entity;
	}
	if (!way) return;
	arrival.way = *way;
	arrival.named = true;
	AsyncLog::InfoF(g_context, "[keyboard] %s: %s at %.0f,%.0f, %.0f cells from where the player came in at %.0f,%.0f (level %d, from %d)",
		what, way->name.c_str(), way->position.x, way->position.y, Distance(way->position, arrival.at), arrival.at.x, arrival.at.y, state.level, state.cameFrom);
}

// An arrival as a place to walk to.
Entity Target(const Arrival& arrival) {
	Entity target = arrival.way;
	if (arrival.named && target.unit == Entity::NoUnit) {
		// An area border: back to where it was crossed, ground the player has
		// walked, not to wherever along it the scanner would put it from here.
		target.id = PlaceOnly;
		target.placeId = 0;
	}
	if (!arrival.named) {
		target = {};
		target.id = PlaceOnly;
		target.kind = EntityModel::Kind::Exit;
		target.category = EntityModel::Category::Exit;
		target.position = arrival.at;
		target.name = Strings::Current().retreatEntrance;
	}
	return target;
}
}

void Note(const Lifecycle& state, const CollisionWorld::World& world, uint64_t now) {
	if (world.level != state.level) return;
	if (g_came.session != state.session || g_came.level != state.level) {
		g_came = {state.session, state.level, {world.player}};
	} else if (now - g_came.lastAt <= HopMs && Distance(world.player, g_came.last) > HopFar) {
		AsyncLog::InfoF(g_context, "[keyboard] hop from %.0f,%.0f to %.0f,%.0f", g_came.last.x, g_came.last.y, world.player.x, world.player.y);
		g_came.hopped = {world.player};
		g_came.hop = true;
		// A pad taken with any control, not only the act key, is learned (PadWatch).
		LevelRoute::Pad to;
		auto* pads = LevelMemory::PadsOf(state);
		if (const auto from = pads ? pads->Nearest(g_came.last, LevelRoute::LandNear) : std::nullopt; from && pads->Used(*from, world.player, to))
			AsyncLog::InfoF(g_context, "[keyboard] hop by the pad at %d,%d class %u to the pad at %d,%d", from->x, from->y, from->padClass, to.x, to.y);
	}
	g_came.last = world.player;
	g_came.lastAt = now;
	if (!g_came.entered.named && Distance(world.player, g_came.entered.at) <= ArriveNear)
		Name(state, g_came.entered, EntityModel::Kind::Exit, ArriveNear, "way in");
	if (g_came.hop && !g_came.hopped.named && Distance(world.player, g_came.hopped.at) <= HopNear)
		Name(state, g_came.hopped, EntityModel::Kind::Object, HopNear, "way in, hopped onto");
}

std::optional<Back> Find(const Lifecycle& state) {
	if (g_came.session != state.session || g_came.level != state.level) return std::nullopt;
	Back back{Target(g_came.entered), g_came.entered.named ? "what the player came in by" : "where the player came in, nothing found there"};
	// Past a hop the way in may be cut off on foot, with no pad known to lead
	// back: then the way onto this ground is the way back.
	LevelRoute::Pad pad;
	if (Scene scene; g_came.hop && Look(state, scene, false)
		&& WalkLeg::NoWay(state, scene, back.target, Play::UseReach + Play::HalfFootprint(back.target))
		&& !LevelMemory::PadWay(state, scene.world, back.target, pad)) {
		AsyncLog::InfoF(g_context, "[keyboard] retreat: no way on foot from %.0f,%.0f to %s at %.0f,%.0f, the way in; to the way onto this ground",
			scene.world.player.x, scene.world.player.y, back.target.name.c_str(), back.target.position.x, back.target.position.y);
		back = {Target(g_came.hopped), g_came.hopped.named ? "what the player hopped onto" : "where the player hopped onto, nothing found there"};
	}
	return back;
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
void Reset() {
	g_came = {};
	g_context = nullptr;
}
}
