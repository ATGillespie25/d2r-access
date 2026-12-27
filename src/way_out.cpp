#include "way_out.h"

#include "current_target.h"
#include "warp_guard.h"

#include <atomic>

namespace D2RAccess::WayOut {
namespace {
std::atomic<uint64_t> g_usedMs{0};
}

bool Busy(const Play::Lifecycle& state, const EntityRadar::Entity& target, uint64_t now) {
	return CurrentTarget::Warps(target) && WarpGuard::Busy(now, g_usedMs.load(), state.levelChangedMs);
}
void Used(const EntityRadar::Entity& target, uint64_t now) {
	if (CurrentTarget::Warps(target)) g_usedMs = now;
}
void Forget() { g_usedMs = 0; }
}
