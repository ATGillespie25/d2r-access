#include "act_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "click_service.h"
#include "combat_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "movement_service.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <iterator>
#include <utility>
#include <vector>

namespace D2RAccess::ActService {
namespace {
using EntityRadar::Entity;

// While the trial of the game's click is on it has the first try (ClickService), and what it does not do goes the mod's own way.
void Use(const Play::Lifecycle& state, Radar::Position player, const Entity target, bool reachable, uint64_t now) {
	if (!ClickService::Take(state, player, target, false, false, now)) MovementService::Use(state, target, reachable);
}

constexpr double UseRange = 20; // Policy: how far to look for something to use, in walking steps

// With no target: the nearest usable thing on screen, which becomes the target and is named.
void UseNearest(const Play::Lifecycle& state, const Play::Scene& scene, uint64_t now) {
	std::vector<Entity> things;
	for (const auto& entity : scene.entities) {
		using EntityRadar::Kind;
		if (entity.unit == Entity::NoUnit) continue;
		if (entity.kind == Kind::Npc || entity.kind == Kind::Object || entity.kind == Kind::Exit || entity.kind == Kind::Corpse)
			things.push_back(entity);
	}
	if (auto items = TargetService::Items(state.player, state.session, false))
		std::move(items->begin(), items->end(), std::back_inserter(things));
	const Entity* nearest = nullptr;
	int fewest = 0;
	for (const auto& thing : things) {
		const int steps = Play::UseSteps(scene.grid, thing);
		if (steps < 0 || steps > UseRange || (nearest && !EntityRadar::UseBefore(thing, steps, *nearest, fewest))) continue;
		if (!CombatTarget::OnScreen(scene.world.player, thing.position)) continue; // only what could be clicked
		nearest = &thing;
		fewest = steps;
	}
	if (!nearest) { ScreenReader::Speak(Strings::Current().targetMissing, true); return; }
	TargetService::Choose(*nearest, CurrentTarget::Source::Use, state.level);
	Use(state, scene.world.player, *nearest, true, now);
}
}

void Strike(const Play::Lifecycle& state, Radar::Position player, const Entity enemy, bool inPlace, bool named, uint64_t now) {
	if (!ClickService::Take(state, player, enemy, inPlace, named, now)) CombatService::Strike(enemy, inPlace, named, now);
}

void Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now) {
	const auto left = ClickService::Tick(state, inPlay, now);
	if (!left || !MovementService::Ready()) return;
	if (left->target.kind == EntityRadar::Kind::Enemy) CombatService::Strike(left->target, left->inPlace, true, now);
	else MovementService::Use(state, left->target, false);
}

void Begin(const Play::Lifecycle& state, bool inPlace, uint64_t now) {
	if (!MovementService::Ready()) return;
	Play::Scene scene;
	if (!Play::Look(state, scene, false, TargetService::Held().Get() != nullptr)) {
		ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
		return;
	}
	const auto* target = Play::TargetNow(state, scene);
	switch (CurrentTarget::ForUse(target)) {
	case CurrentTarget::Act::Lost:
		// Off the ground by the last press, whose answer is still to come and serves for both.
		if (ActWatch::Owes(target->entity)) break;
		[[fallthrough]];
	case CurrentTarget::Act::Nowhere: (void)Play::SayAbsent(*target); break;
	case CurrentTarget::Act::Walk:    MovementService::WalkTo(state, target->entity, true); break;
	case CurrentTarget::Act::Use:     Use(state, scene.world.player, target->entity, false, now); break;
	case CurrentTarget::Act::Strike:
		if (inPlace || CombatTarget::OnScreen(scene.world.player, target->entity.position)) Strike(state, scene.world.player, target->entity, inPlace, false, now);
		else MovementService::Approach(state, target->entity);
		break;
	case CurrentTarget::Act::Nearest: UseNearest(state, scene, now); break;
	}
}
}
