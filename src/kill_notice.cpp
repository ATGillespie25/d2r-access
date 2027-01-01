#include "kill_notice.h"

#include "async_log.h"
#include "enemies_about.h"
#include "game_session.h"
#include "kill_watch.h"
#include "map_survey.h"
#include "movement_service.h"
#include "native_entities.h"
#include "news.h"
#include "pack_service.h"
#include "phrase.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <algorithm>
#include <vector>

namespace D2RAccess::KillNotice {
namespace {
const D2RL::PluginContext* g_context = nullptr;
KillWatch::Watch g_watch{MapSurvey::Settings{}.missesBeforeForgetting};
bool g_owesNone = false; // OwesNone

// The game has nobody left that Tab would go to, and the player goes after nobody who lives: one just named may stand a
// step past the edge of the screen (2026-12-30). A world that can't be read says no such thing.
bool NoneLeft() {
	if (const auto* held = TargetService::Held().Get(); held && held->entity.kind == EntityModel::Kind::Enemy
		&& held->loss == CurrentTarget::Loss::None && !g_watch.Told(held->entity.id)) return false;
	EnemiesAbout::Reset(); // as it is now: the last answer can be from before the death
	return EnemiesAbout::Any() == false;
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now) {
	g_watch.Struck(enemy, state.session, state.level, now);
}

bool Elite(const EntityModel::Entity& enemy) { return enemy.enemy.important || enemy.enemy.boss; }

bool Claim(const EntityModel::Entity& enemy, bool asked) {
	if (g_watch.Claim(enemy.id, asked)) return g_owesNone = true;
	ScreenReader::Withhold(enemy.name, "outcome", "already named");
	return false;
}

void Died(const EntityModel::Entity& enemy, bool asked) {
	const auto kind = Elite(enemy) ? News::Kind::EliteKill : News::Kind::Kill;
	// A member of a pack: its death is claimed and left to the pack's end.
	if (!asked && PackService::Silences(enemy)) {
		if (Claim(enemy, false)) ScreenReader::Withhold(enemy.name, "outcome", "merged");
		return;
	}
	if (asked) {
		if (News::Told(kind, enemy.id) || Claim(enemy, true))
			ScreenReader::Speak(TargetService::LossText(CurrentTarget::Loss::Dead, Play::NameOf(enemy)), true);
		return;
	}
	if (!Claim(enemy, false)) return;
	News::Note({.kind = kind, .words = [enemy]() -> std::string {
		if (!Elite(enemy) && NoneLeft()) return {}; // "No enemies" tells it
		const auto& strings = Strings::Current();
		return TargetService::JustNamed(enemy) ? Phrase::Bare(strings.targetDead) : Phrase::Formatted(strings.targetKilled, Play::NameOf(enemy));
	}, .about = enemy.id});
	NoteNone();
}

void NoteNone() {
	News::Note({.kind = News::Kind::NoEnemies, .words = []() -> std::string {
		if (!NoneLeft()) return {};
		NoneSettled();
		return Strings::Current().targetNone;
	}});
}
void NotePackDead() {
	News::Note({.kind = News::Kind::NoEnemies, .words = []() -> std::string {
		if (!NoneLeft()) return Strings::Current().packDead;
		NoneSettled();
		return Strings::Current().targetNone;
	}});
}
void SayPackDead() {
	if (NoneLeft()) {
		ScreenReader::Speak(Strings::Current().targetNone, true);
		return NoneTold();
	}
	ScreenReader::Speak(Strings::Current().packDead, true);
	News::Told(News::Kind::NoEnemies);
}
void SayNone() {
	ScreenReader::Speak(Strings::Current().targetNone, true);
	NoneTold();
}
void NoneTold() {
	News::Told(News::Kind::Kill);
	News::Told(News::Kind::NoEnemies);
	NoneSettled();
}

void Said(uint32_t id) { g_watch.Done(id); }
bool Told(uint32_t id) { return g_watch.Told(id); }
bool Unnoted() {
	const auto& struck = g_watch.Enemy();
	if (!struck) return false;
	const auto dead = NativeEntities::LastDeadMonsters();
	return std::ranges::find(dead, struck->id) != dead.end();
}
void Alive(uint32_t id) { g_watch.Alive(id); }
bool OwesNone() { return g_owesNone; }
void NoneSettled() noexcept { g_owesNone = false; }
void Clear() noexcept {
	g_watch.Clear();
	g_owesNone = false;
}

void Tick(const Play::Lifecycle& state, uint64_t now) {
	if (!g_watch.Due(state.session, state.level, MovementService::CurrentMode() == MovementService::Mode::Fight, now)) return;
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities, {.wholeLevel = true})) return;
	const uint32_t id = g_watch.Enemy()->id;
	const auto dead = NativeEntities::LastDeadMonsters();
	using Look = KillWatch::Watch::Look;
	const auto killed = g_watch.Seen(std::ranges::find(dead, id) != dead.end() ? Look::Dead
		: std::ranges::any_of(entities, [id](const auto& entity) { return entity.kind == EntityModel::Kind::Enemy && entity.id == id; })
			? Look::Alive : Look::Absent);
	if (!killed) {
		if (!g_watch.Armed()) AsyncLog::InfoF(g_context, "[keyboard] id=%u is gone: its death is not watched for any more", id);
		return;
	}
	AsyncLog::InfoF(g_context, "[keyboard] id=%u died after the last strike", killed->id);
	Died(*killed, false);
	TargetService::Finish(*killed, "dead, and said so");
}
}
