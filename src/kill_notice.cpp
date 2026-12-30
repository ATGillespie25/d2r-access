#include "kill_notice.h"

#include "async_log.h"
#include "kill_watch.h"
#include "movement_service.h"
#include "native_entities.h"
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
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Struck(const Play::Lifecycle& state, const EntityModel::Entity& enemy, uint64_t now) {
	g_watch.Struck(enemy, state.session, state.level, now);
}

bool Claim(uint32_t id, const std::string& name, bool asked) {
	const uint64_t now = GetTickCount64();
	TargetService::Held().Died(id, now);
	if (g_watch.Claim(id, asked, now)) return true;
	ScreenReader::Withhold(name, "outcome", "already named");
	return false;
}

void Died(uint32_t id, const std::string& name, By by) {
	if (!Claim(id, name, by == By::Key)) return;
	const auto& strings = Strings::Current();
	std::string text = TargetService::LossText(CurrentTarget::Loss::Dead, name);
	// Noticed only after the player went on to another enemy, its name could be taken for that one's.
	const auto* held = TargetService::Held().Get();
	if (by == By::Itself && held && held->entity.kind == EntityModel::Kind::Enemy && held->entity.id != id) text = strings.lastDead;
	ScreenReader::Tell(text, {.kind = Kind, .about = {0}, .interrupt = by != By::Itself, .lifeMs = KillWatch::DeathLifeMs,
		.overtaken = strings.lastDead});
}

void Said(uint32_t id) { g_watch.Done(id, GetTickCount64()); }
bool Told(uint32_t id) { return g_watch.Told(id, GetTickCount64()); }
void Clear() noexcept { g_watch.Clear(); }

void Tick(const Play::Lifecycle& state, uint64_t now) {
	if (!g_watch.Due(state.session, state.level, MovementService::CurrentMode() == MovementService::Mode::Fight, now)) return;
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities, {.wholeLevel = true})) return;
	const auto dead = NativeEntities::LastDeadMonsters();
	const auto killed = g_watch.Seen(std::ranges::find(dead, g_watch.Enemy()->id) != dead.end());
	if (!killed) return;
	AsyncLog::InfoF(g_context, "[keyboard] id=%u died after the last strike", killed->id);
	Died(killed->id, Play::NameOf(*killed), By::Itself); // before the target is let go: it may still be this one
	TargetService::Finish(*killed, "dead, and said so");
}
}
