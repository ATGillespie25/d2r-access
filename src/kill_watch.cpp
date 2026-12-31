#include "kill_watch.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::KillWatch {
void Watch::Struck(const EntityModel::Entity& enemy, uint64_t session, int level, uint64_t now) {
	if (!enemy_ || enemy_->id != enemy.id) look_ = now + LookMs;
	enemy_ = enemy;
	session_ = session;
	level_ = level;
	misses_ = 0;
	Alive(enemy.id);
}

void Watch::Done(uint32_t id) {
	if (enemy_ && enemy_->id == id) enemy_.reset();
	if (Told(id)) return;
	told_[next_] = id;
	next_ = (next_ + 1) % told_.size();
}

void Watch::Alive(uint32_t id) { std::ranges::replace(told_, id, 0u); }

bool Watch::Told(uint32_t id) const { return id && std::ranges::find(told_, id) != told_.end(); }

bool Watch::Claim(uint32_t id, bool asked) {
	if (Told(id) && !asked) return false;
	Done(id);
	return true;
}

bool Watch::Due(uint64_t session, int level, bool fighting, uint64_t now) {
	if (!enemy_) return false;
	if (session != session_ || level != level_) { enemy_.reset(); return false; }
	if (fighting || now < look_) return false;
	look_ = now + LookMs;
	return true;
}

std::optional<EntityModel::Entity> Watch::Seen(Look look) {
	if (!enemy_) return std::nullopt;
	if (look == Look::Dead) return std::exchange(enemy_, std::nullopt);
	misses_ = look == Look::Alive ? 0 : misses_ + 1;
	if (misses_ >= missesBeforeGone_) enemy_.reset();
	return std::nullopt;
}
}
