#include "act_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "combat_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "kill_notice.h"
#include "movement_service.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <iterator>
#include <optional>
#include <utility>
#include <vector>

namespace D2RAccess::ActService {
namespace {
using EntityModel::Entity;

constexpr double UseRange = 20; // GUESS: how far to look for something to use, in walking steps

// With no target: the nearest usable thing on screen, which becomes the target and is named.
void UseNearest(const Play::Lifecycle& state, const Play::Scene& scene) {
	std::vector<Entity> things;
	for (const auto& entity : scene.entities) {
		using EntityModel::Kind;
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
		if (steps < 0 || steps > UseRange || (nearest && !EntityModel::UseBefore(thing, steps, *nearest, fewest))) continue;
		if (!CombatTarget::OnScreen(scene.world.player, thing.position)) continue; // only what could be clicked
		nearest = &thing;
		fewest = steps;
	}
	if (!nearest) { ScreenReader::Speak(Strings::Current().nothingNear, true); return; }
	TargetService::Choose(*nearest, CurrentTarget::Source::Use);
	MovementService::Use(state, *nearest, true);
}

// The time after a kill (CurrentTarget::Holder::Died): the nearest enemy on screen, named with its direction and struck.
// With none, what the key does with nothing chosen; so soon after the kill that the press was meant for the enemy, only
// that there is none. `dead`: the target, found dead by this press.
void GoOn(const Play::Lifecycle& state, const Play::Scene& scene, const std::optional<CurrentTarget::Tracked>& dead, bool inPlace, uint64_t now) {
	auto& held = TargetService::Held();
	const auto told = [&] {
		if (dead) KillNotice::Died(dead->entity.id, Play::NameOf(dead->entity), KillNotice::By::Itself);
	};
	if (const auto ranked = Play::Monsters(scene); !ranked.empty()) {
		told(); // before the next is chosen: it goes with that one's name
		const Entity enemy = ranked.front().entity;
		TargetService::Choose(enemy, CurrentTarget::Source::Fight);
		ScreenReader::SpeakOver(Play::Toward(enemy, scene.world.player, Play::NameOf(enemy)), KillNotice::Kind);
		CombatService::Strike(state, enemy, inPlace, true, now, true);
		return;
	}
	const auto& none = Strings::Current().targetNone;
	if (held.JustKilled(now)) {
		if (dead) (void)KillNotice::Claim(dead->entity.id, Play::NameOf(dead->entity), false); // "No enemies" says it
		if (held.SayNone()) ScreenReader::SpeakOver(none, KillNotice::Kind);
		else ScreenReader::Withhold(none, "order", "already named");
		return;
	}
	told();
	UseNearest(state, scene);
}
}

void Begin(const Play::Lifecycle& state, bool inPlace, uint64_t now) {
	if (!MovementService::Ready()) return;
	Play::Scene scene;
	if (!Play::Look(state, scene, false, TargetService::Held().Get() != nullptr)) {
		ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
		return;
	}
	const auto* target = Play::TargetNow(state, scene);
	std::optional<CurrentTarget::Tracked> dead;
	if (target && target->loss == CurrentTarget::Loss::Dead && target->entity.kind == EntityModel::Kind::Enemy) {
		dead = *target;
		TargetService::Held().Died(dead->entity.id, now);
		TargetService::Clear("dead at the act key");
		target = nullptr;
	}
	if (!target && (dead || TargetService::Held().AfterKill(now))) {
		// Without the entities there is no telling whether an enemy is near.
		if (!scene.read) ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
		else GoOn(state, scene, dead, inPlace, now);
		return;
	}
	switch (CurrentTarget::ForUse(target)) {
	case CurrentTarget::Act::Lost:
		// Off the ground by the last press, whose answer is still to come and serves for both.
		if (ActWatch::Owes(target->entity)) {
			ScreenReader::Withhold(Play::NameOf(target->entity), "outcome", "merged");
			break;
		}
		[[fallthrough]];
	case CurrentTarget::Act::Nowhere: (void)Play::SayAbsent(*target); break;
	case CurrentTarget::Act::Walk:    MovementService::WalkTo(state, target->entity, true); break;
	case CurrentTarget::Act::Use:     MovementService::Use(state, target->entity, false); break;
	case CurrentTarget::Act::Strike:
		CombatService::Strike(state, target->entity, inPlace, CombatTarget::OnScreen(scene.world.player, target->entity.position), now);
		break;
	case CurrentTarget::Act::Nearest: UseNearest(state, scene); break;
	}
}
}
