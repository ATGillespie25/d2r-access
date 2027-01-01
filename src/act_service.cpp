#include "act_service.h"

#include "act_watch.h"
#include "body_state.h"
#include "async_log.h"
#include "combat_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "kill_notice.h"
#include "movement_service.h"
#include "own_drops_service.h"
#include "pack_service.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

namespace D2RAccess::ActService {
namespace {
using EntityModel::Entity;

constexpr double UseRange = 20; // GUESS: how far to look for something to use, in walking steps

// The nearest loot or chest on screen, which becomes the target and is named. Not what the player dropped themselves.
void UseNearest(const Play::Lifecycle& state, const Play::Scene& scene) {
	std::vector<Entity> things;
	std::ranges::copy_if(scene.entities, std::back_inserter(things), CurrentTarget::TakenUnasked);
	if (const auto items = TargetService::Items(state.player, state.session, false)) {
		OwnDropsService::Seen(*items);
		std::ranges::copy_if(*items, std::back_inserter(things), [](const Entity& item) {
			return CurrentTarget::TakenUnasked(item) && !OwnDropsService::Own(item); });
	}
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

// With no target: the nearest enemy on screen, named with its direction and struck, and only without one loot or a chest.
// After a kill the player hears once that nobody is left, by this press or before it, and only then is sent to the loot.
// `dead`: the target, found dead by this press.
void TakeNearest(const Play::Lifecycle& state, const Play::Scene& scene, const std::optional<Entity>& dead, bool inPlace, uint64_t now) {
	if (const auto ranked = Play::Monsters(scene); !ranked.empty()) {
		const Entity enemy = ranked.front().entity;
		TargetService::Choose(enemy, CurrentTarget::Source::Fight);
		ScreenReader::Speak(Play::Toward(enemy, scene.world.player, Play::RankedName(enemy)), true);
		TargetService::Named(enemy);
		if (dead) KillNotice::Died(*dead, false);
		CombatService::Strike(state, enemy, inPlace, true, now, true);
		return;
	}
	if (dead) (void)KillNotice::Claim(*dead, false); // "No enemies" says it
	if (KillNotice::OwesNone()) KillNotice::SayNone();
	else UseNearest(state, scene);
}
}

void Begin(const Play::Lifecycle& state, bool inPlace, uint64_t now) {
	if (!MovementService::Ready()) return;
	Play::Scene scene;
	if (!Play::Look(state, scene, false, TargetService::Held().Get() != nullptr)) {
		ScreenReader::Speak(Strings::Current().worldUnread, true);
		return;
	}
	// F strikes a pack's aim as it is now: this press may turn to a nearer one.
	if (PackService::Active())
		(void)PackService::Follow(scene, Play::Monsters(scene), !MovementService::Underway() && !BodyState::Busy(BodyState::Now().body));
	const auto* target = Play::TargetNow(state, scene);
	std::optional<Entity> dead;
	if (target && target->loss == CurrentTarget::Loss::Dead && target->entity.kind == EntityModel::Kind::Enemy) {
		dead = target->entity;
		TargetService::Clear("dead at the act key");
		target = nullptr;
	}
	const auto act = CurrentTarget::ForUse(target);
	if (act == CurrentTarget::Act::Walk || act == CurrentTarget::Act::Use) KillNotice::NoneSettled();
	switch (act) {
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
	case CurrentTarget::Act::Nearest:
		// Without the entities there is no telling whether an enemy is near.
		if (!scene.read) ScreenReader::Speak(Strings::Current().worldUnread, true);
		else TakeNearest(state, scene, dead, inPlace, now);
		break;
	}
}
}
