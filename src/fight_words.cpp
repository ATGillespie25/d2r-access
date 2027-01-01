#include "fight_words.h"

#include "game_session.h"
#include "kill_notice.h"
#include "news.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <algorithm>

namespace D2RAccess::FightWords {
namespace {
using EntityModel::Entity;
using Play::Format;
using Play::Look;
using Play::Scene;
using CollisionWorld::Position;

// "Fallen, left", or "Next, left" for another of the same name, from where the player stands now; nothing once it is gone,
// or the player has turned to another.
std::string NextNow(const Entity& enemy, bool alike) {
	if (const auto* held = TargetService::Held().Get(); held && held->entity.kind == EntityModel::Kind::Enemy
		&& !CurrentTarget::Same(held->entity, enemy)) return {};
	Scene scene;
	if (!Look(GameSession::Now(), scene, false) || !scene.read) return {};
	const auto now = std::ranges::find_if(scene.entities, [&](const Entity& entity) { return CurrentTarget::Same(entity, enemy); });
	if (now == scene.entities.end()) return {};
	TargetService::Named(*now);
	return Play::Toward(*now, scene.world.player, alike ? std::string(Strings::Current().targetNext) : Play::RankedName(*now));
}

// What a hold finds after its press is news. The next enemy's name tells the death of an ordinary one before it.
void NoteOfHold(const CurrentTarget::Aim& aim, bool none) {
	const auto& strings = Strings::Current();
	if (aim.loss == CurrentTarget::Loss::Dead) {
		if (aim.chosen && !KillNotice::Elite(aim.lost)) (void)KillNotice::Claim(aim.lost, false);
		else KillNotice::Died(aim.lost, false);
	} else if (aim.loss != CurrentTarget::Loss::None && !KillNotice::Told(aim.lost.id)) {
		TargetService::NoteOutcome(aim.lost, strings.targetGone);
		KillNotice::Said(aim.lost.id);
	}
	if (aim.chosen) {
		const Entity& next = aim.at->entity;
		const bool alike = aim.loss == CurrentTarget::Loss::Dead && next.name == aim.lost.name;
		News::Note({.kind = News::Kind::NextEnemy, .words = [next, alike] { return NextNow(next, alike); }, .about = next.id});
	} else if (aim.away) TargetService::NoteOutcome(*aim.away, strings.targetOutOfReach);
	else if (none && !aim.at && !aim.stop) KillNotice::NoteNone();
}
}

std::string AnswerOf(const CurrentTarget::Aim& aim, bool none, Position player) {
	const auto& strings = Strings::Current();
	std::string text, next;
	if (aim.chosen) next = Play::Toward(aim.at->entity, player, Play::RankedName(aim.at->entity));
	else if (aim.away) next = Format(strings.targetOutOfReach, Play::NameOf(*aim.away).c_str());
	else if (none && !aim.at && !aim.stop) {
		next = strings.targetNone;
		KillNotice::NoneTold();
	}
	if (aim.loss == CurrentTarget::Loss::Dead) {
		if (next.empty() || aim.chosen) KillNotice::Died(aim.lost, next.empty());
		else (void)KillNotice::Claim(aim.lost, false); // "No enemies" tells it
	} else if (aim.loss != CurrentTarget::Loss::None) {
		text = TargetService::LossText(aim.loss, Play::NameOf(aim.lost));
		KillNotice::Said(aim.lost.id);
	}
	if (!text.empty() && !next.empty()) text += ". ";
	return text + next;
}

void TellOfHold(const CurrentTarget::Aim& aim, bool none, bool begins, bool follows, Position player) {
	if (!begins) return NoteOfHold(aim, none);
	const auto text = AnswerOf(aim, none, player);
	if (text.empty()) return;
	ScreenReader::Speak(text, !follows);
	if (aim.chosen) TargetService::Named(aim.at->entity);
}
}
