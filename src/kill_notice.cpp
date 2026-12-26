#include "kill_notice.h"

#include "async_log.h"
#include "kill_watch.h"
#include "movement_service.h"
#include "native_entities.h"
#include "play_scene.h"
#include "screen_reader.h"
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

void Struck(const Play::Lifecycle& state, const EntityRadar::Entity& enemy, uint64_t now) {
	g_watch.Struck(enemy, state.session, state.level, now);
}

void Said(uint32_t id) { g_watch.Done(id, GetTickCount64()); }
bool Told(uint32_t id) { return g_watch.Told(id, GetTickCount64()); }
void Clear() noexcept { g_watch.Clear(); }

void Tick(const Play::Lifecycle& state, uint64_t now) {
	if (!g_watch.Due(state.session, state.level, MovementService::CurrentMode() == MovementService::Mode::Fight, now)) return;
	std::vector<EntityRadar::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities, false, false, true)) return;
	const auto dead = NativeEntities::LastDeadMonsters();
	const auto killed = g_watch.Seen(std::ranges::find(dead, g_watch.Enemy()->id) != dead.end());
	if (!killed) return;
	AsyncLog::InfoF(g_context, "[keyboard] id=%u died after the last strike", killed->id);
	g_watch.Done(killed->id, now);
	TargetService::Finish(*killed, "dead, and said so");
	ScreenReader::Tell(TargetService::LossText(CurrentTarget::Loss::Dead, Play::NameOf(*killed)), {"fight", {0}});
}
}
