#include "crosshair.h"

#include "combat_target.h"

#include <algorithm>

namespace D2RAccess::Crosshair {
namespace {
constexpr uint32_t MonsterUnit = 1; // the game's unit type, as NativeHover::Target holds it
}

std::optional<Lock> Tracker::Update(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities,
	std::optional<Aim> aim, uint64_t nowMs, const Settings& settings) {
	const EntityModel::Entity* target = nullptr;
	if (aim && aim->type == MonsterUnit) {
		const auto found = std::find_if(entities.begin(), entities.end(), [&](const EntityModel::Entity& entity) {
			return entity.kind == EntityModel::Kind::Enemy && entity.id == aim->id;
		});
		// The game aims through walls; like every automatic cue, this one keeps to what is in sight (docs/target-sight.md).
		if (found != entities.end() && EntityModel::LineOfSight(world, world.player, found->position)) target = &*found;
	}
	std::erase_if(heard_, [&](uint32_t id) {
		return std::none_of(entities.begin(), entities.end(), [&](const EntityModel::Entity& entity) {
			return entity.kind == EntityModel::Kind::Enemy && entity.id == id && CombatTarget::OnScreen(world.player, entity.position); });
	});
	// Held, or back after a hop: quiet.
	if (!target || std::find(heard_.begin(), heard_.end(), target->id) != heard_.end()) return std::nullopt;
	if (lastMs_ && nowMs - *lastMs_ < settings.gapMs) return std::nullopt;
	heard_.push_back(target->id);
	lastMs_ = nowMs;
	return Lock{target->id, EntityCues::BearingOf(world.player, target->position)};
}
}
