#include "play_scene.h"

#include "kill_notice.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "look_cost.h"
#include "native_entities.h"
#include "native_world.h"
#include "pack_service.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_readout.h"
#include "target_service.h"
#include "zone_transitions.h"
#include "native_actions.h"
#include "native_level_exits.h"
#include "walk_obstacles.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::Play {
using EntityModel::Entity;
using NativeActions::Unit;
using CollisionWorld::Position;

namespace {
// A walk's world: the immobile monsters and the refused cells shut (Shut), and
// each immobile monster's footprint its stamp, so it is walked up to from round it.
void Obstruct(const Lifecycle& state, Scene& scene) {
	for (const auto& entity : scene.entities)
		if (entity.immobile && entity.unit == static_cast<uint8_t>(Unit::Monster))
			LevelMemory::NoteImmobile(state.session, state.level, entity.id, entity.position);
	LevelMemory::ExpireRefusals(scene.world, GetTickCount64());
	WalkObstacles::Stamp(scene.world, LevelMemory::Shut(scene.world));
	for (auto& entity : scene.entities) {
		if (!entity.immobile || entity.footprint.width) continue;
		const auto stamp = WalkObstacles::Footprint(scene.world, entity.position);
		if (stamp.empty()) continue;
		const auto [left, right] = std::minmax_element(stamp.begin(), stamp.end(), [](auto a, auto b) { return a.x < b.x; });
		const auto [top, bottom] = std::minmax_element(stamp.begin(), stamp.end(), [](auto a, auto b) { return a.y < b.y; });
		entity.footprint = {static_cast<uint32_t>(right->x - left->x + 1), static_cast<uint32_t>(bottom->y - top->y + 1)};
	}
}
}
bool Look(const Lifecycle& state, Scene& scene, bool exits, bool wholeLevel, const std::optional<Errand>& errand) {
	{
		const LookCost::Timer timer(LookCost::Part::World);
		if (!NativeWorld::Read(state.player, state.session, state.level, scene.world)) return false;
	}
	{
		const LookCost::Timer timer(LookCost::Part::Things);
		scene.read = NativeEntities::Read(state.player, state.session, scene.entities,
			{.distantExits = exits, .levelBearings = exits, .wholeLevel = wholeLevel});
	}
	if (scene.read) scene.dead = NativeEntities::LastDeadMonsters();
	else scene.entities.clear();
	if (errand) {
		Obstruct(state, scene);
		KnownGroundService::Limit(state, scene.world, *errand);
	}
	{
		const LookCost::Timer timer(LookCost::Part::Ground);
		scene.grid = Navigation::Build(scene.world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
	}
	LevelMemory::NotePads(state, scene.entities);
	// An area border is walked across where both levels' floor meets.
	if (NativeLevelExits::Layout layout; exits && NativeEntities::ReadLayout(state.player, true, layout)) {
		const auto crossings = ZoneTransitions::Find(scene.world, layout, Navigation::MaxRadius);
		for (auto& entity : scene.entities) ZoneTransitions::MoveToCrossing(entity, crossings);
	}
	return true;
}

std::optional<Scene> Round(const Scene& scene, const Entity& enemy) {
	auto shut = LevelMemory::Shut(scene.world);
	if (shut.empty()) return std::nullopt;
	const auto own = WalkObstacles::Footprint(scene.world, enemy.position);
	std::erase_if(shut, [&](const auto& cell) { return std::ranges::find(own, cell) != own.end(); });
	if (shut.empty()) return std::nullopt;
	std::optional<Scene> round = scene;
	WalkObstacles::Stamp(round->world, shut);
	round->grid = Navigation::Build(round->world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
	return Steps(round->grid, enemy.position, Margin(enemy)) >= 0 ? std::move(round) : std::nullopt;
}

// What `scene` shows of a thing followed; the ground's items are read only for one of them.
CurrentTarget::Reading ReadingOf(const Lifecycle& state, const Scene& scene, const Entity* thing, bool decisive) {
	CurrentTarget::Reading reading;
	reading.now = GetTickCount64();
	reading.player = scene.world.player;
	if (scene.read) reading.things = &scene.entities;
	if (thing && thing->kind == EntityModel::Kind::Item) reading.items = TargetService::Items(state.player, state.session, true);
	reading.dead = scene.dead;
	reading.decisive = decisive;
	return reading;
}

// The target as it is now, for a key that acts on it: null when none is chosen. A kill quest's
// boss is its unit once that is loaded.
const CurrentTarget::Tracked* TargetNow(const Lifecycle& state, const Scene& scene) {
	const auto* target = TargetService::Held().Get();
	if (!target) return nullptr;
	// A pack's aim is moved on first, so that a member dead or gone is not what the key finds.
	if (PackService::Active()) {
		(void)PackService::Follow(scene, Monsters(scene), false, {true, CombatTarget::RangedReach, std::nullopt}, true);
		target = TargetService::Held().Get();
		if (!target) return nullptr;
	}
	TargetService::Observe(ReadingOf(state, scene, &target->entity, true));
	if (scene.read) TargetService::Held().Promote(scene.entities);
	TargetService::Log("quest boss");
	return TargetService::Held().Get();
}
// Says that the target is lost, or not to be found, and is no place to go. A lost one is let go.
bool SayAbsent(const CurrentTarget::Tracked& target, bool asked) {
	const bool lost = target.loss != CurrentTarget::Loss::None;
	if (!lost && target.placed) return false;
	SayLost(target, asked);
	if (lost) TargetService::Clear("lost, and said so");
	return true;
}
void SayLost(const CurrentTarget::Tracked& target, bool asked) {
	const bool lost = target.loss != CurrentTarget::Loss::None, enemy = lost && target.entity.kind == EntityModel::Kind::Enemy;
	if (enemy && target.loss == CurrentTarget::Loss::Dead) return KillNotice::Died(target.entity, asked);
	const bool told = enemy && KillNotice::Told(target.entity.id);
	if (enemy) KillNotice::Said(target.entity.id);
	const char* format = lost ? Strings::Current().targetGone : Strings::Current().targetOutOfReach;
	if (asked) ScreenReader::Speak(Phrase::Formatted(format, NameOf(target.entity)), true);
	else if (told) ScreenReader::Withhold(NameOf(target.entity), "outcome", "already named");
	else TargetService::NoteOutcome(target.entity, format);
}
void SayRefused(const Entity& target) {
	ScreenReader::Speak(Format(Strings::Current().outcomeRefused, NameOf(target).c_str()), true);
}

std::vector<CombatTarget::Candidate> Monsters(const Scene& scene) {
	auto ranked = CombatTarget::Rank(scene.world, scene.grid, scene.entities);
	std::erase_if(ranked, [&](const CombatTarget::Candidate& monster) {
		return !CombatTarget::OnScreen(scene.world.player, monster.entity.position);
	});
	return ranked;
}

// Walking steps to a thing: its own cells carry its collision, so the count is
// the fewest steps to any cell within `margin` of it. -1 when none is reached.
int Steps(const Navigation::Grid& grid, Position position, int margin) {
	int fewest = -1;
	const int x = static_cast<int>(std::lround(position.x)), y = static_cast<int>(std::lround(position.y));
	for (int dy = -margin; dy <= margin; ++dy) {
		for (int dx = -margin; dx <= margin; ++dx) {
			const auto* cell = grid.At(x + dx, y + dy);
			if (cell && cell->steps >= 0 && (fewest < 0 || cell->steps < fewest)) fewest = cell->steps;
		}
	}
	return fewest;
}
// A teleport pad at a walkway's end stands on a cell the game marks shut, the drop beyond it, so no cell beside it holds the
// body. Its own reach is two cells, and the walkway gets that near.
int UseSteps(const Navigation::Grid& grid, const Entity& entity, const std::vector<Position>& spent) {
	const auto cells = UsedFrom(entity);
	if (!cells) return Steps(grid, entity.position, Margin(entity));
	int fewest = -1;
	for (int y = cells->minY; y <= cells->maxY; ++y)
		for (int x = cells->minX; x <= cells->maxX; ++x) {
			const auto* cell = cells->Has(x, y) ? grid.At(x, y) : nullptr;
			if (!cell || cell->steps < 0 || (fewest >= 0 && cell->steps >= fewest)) continue;
			if (std::ranges::none_of(spent, [&](Position at) { return at.x == x && at.y == y; })) fewest = cell->steps;
		}
	return fewest;
}

std::string Toward(const Entity& enemy, Position player, const std::string& name) {
	return TargetReadout::Way(name, {enemy.position.x - player.x, enemy.position.y - player.y}, Distance(player, enemy.position), Strings::Current());
}

std::string NameOf(const Entity& entity) {
	return TargetReadout::Name(entity, entity.destinationLevel ? NativeEntities::LevelName(entity.destinationLevel) : std::string{}, Strings::Current());
}

std::string RankedName(const Entity& entity) { return TargetReadout::Ranked(entity, NameOf(entity), Strings::Current()); }

std::string Describe(const Entity& entity, Position offset, double distance, const std::string& detail, bool asked) {
	return TargetReadout::Full(entity, NameOf(entity), offset, distance, detail, asked, Strings::Current());
}
std::string Describe(const CollisionWorld::World& world, const Entity& entity, int steps) {
	return Describe(entity, {entity.position.x - world.player.x, entity.position.y - world.player.y},
		steps >= 0 ? static_cast<double>(steps) : Distance(world.player, entity.position));
}
}
