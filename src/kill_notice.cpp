#include "kill_notice.h"

#include "async_log.h"
#include "game_session.h"
#include "kill_watch.h"
#include "movement_service.h"
#include "native_entities.h"
#include "news.h"
#include "phrase.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <windows.h>
#include <algorithm>
#include <vector>

namespace D2RAccess::KillNotice {
namespace {
const D2RL::PluginContext* g_context = nullptr;
KillWatch::Watch g_watch;

// The game has nobody left that Tab would go to. One silence asks for each fact it looks at.
bool NoneLeft() {
	static uint64_t looked = 0;
	static bool none = false;
	if (const uint64_t now = GetTickCount64(); now - looked >= KillWatch::LookMs) {
		looked = now;
		Play::Scene scene;
		none = Play::Look(GameSession::Now(), scene, false) && scene.read && Play::Monsters(scene).empty();
	}
	return none;
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now) {
	g_watch.Struck(enemy, state.session, state.level, now);
}

bool Elite(const EntityModel::Entity& enemy) { return enemy.enemy.important || enemy.enemy.boss; }

bool Claim(const EntityModel::Entity& enemy, bool asked) {
	if (g_watch.Claim(enemy.id, asked, GetTickCount64())) return true;
	ScreenReader::Withhold(enemy.name, "outcome", "already named");
	return false;
}

void Died(const EntityModel::Entity& enemy, bool asked) {
	const auto kind = Elite(enemy) ? News::Kind::EliteKill : News::Kind::Kill;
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
	News::Note({.kind = News::Kind::NoEnemies, .words = [] { return NoneLeft() ? std::string(Strings::Current().targetNone) : std::string{}; }});
}
void SayNone() {
	ScreenReader::Speak(Strings::Current().targetNone, true);
	News::Told(News::Kind::Kill);
	News::Told(News::Kind::NoEnemies);
}

void Said(uint32_t id) { g_watch.Done(id, GetTickCount64()); }
bool Told(uint32_t id) { return g_watch.Told(id, GetTickCount64()); }
bool JustKilled() { return g_watch.JustTold(GetTickCount64()); }
void Clear() noexcept { g_watch.Clear(); }

void Tick(const Play::Lifecycle& state, uint64_t now) {
	if (!g_watch.Due(state.session, state.level, MovementService::CurrentMode() == MovementService::Mode::Fight, now)) return;
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities, {.wholeLevel = true})) return;
	const auto dead = NativeEntities::LastDeadMonsters();
	const auto killed = g_watch.Seen(std::ranges::find(dead, g_watch.Enemy()->id) != dead.end());
	if (!killed) return;
	AsyncLog::InfoF(g_context, "[keyboard] id=%u died after the last strike", killed->id);
	Died(*killed, false);
	TargetService::Finish(*killed, "dead, and said so");
}
}
