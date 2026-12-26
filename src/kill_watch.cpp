#include "kill_watch.h"

#include <utility>

namespace D2RAccess::KillWatch {
void Watch::Struck(const EntityRadar::Entity& enemy, uint64_t session, int level, uint64_t now) {
	if (!enemy_ || enemy_->id != enemy.id) look_ = now + LookMs;
	enemy_ = enemy;
	session_ = session;
	level_ = level;
	struck_ = now;
}

bool Watch::Due(uint64_t session, int level, bool fighting, uint64_t now) {
	if (!enemy_) return false;
	if (session != session_ || level != level_ || now - struck_ >= LongestMs) { enemy_.reset(); return false; }
	if (fighting || now < look_) return false;
	look_ = now + LookMs;
	return true;
}

std::optional<EntityRadar::Entity> Watch::Seen(bool dead) {
	return dead ? std::exchange(enemy_, std::nullopt) : std::nullopt;
}
}
