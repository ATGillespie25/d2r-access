#include "kill_watch.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::KillWatch {
void Watch::Struck(const EntityModel::Entity& enemy, uint64_t session, int level, uint64_t now) {
	if (!enemy_ || enemy_->id != enemy.id) look_ = now + LookMs;
	enemy_ = enemy;
	session_ = session;
	level_ = level;
	struck_ = now;
	for (auto& ended : told_) if (ended.id == enemy.id) ended = {};
}

void Watch::Done(uint32_t id, uint64_t now) {
	if (enemy_ && enemy_->id == id) enemy_.reset();
	auto entry = std::ranges::find(told_, id, &Ended::id);
	if (entry == told_.end()) entry = std::ranges::min_element(told_, {}, &Ended::at);
	*entry = {id, now};
}

bool Watch::ToldWithin(uint32_t id, uint64_t now, uint64_t ms) const {
	return std::ranges::any_of(told_, [&](const Ended& ended) { return ended.at && ended.id == id && now - ended.at < ms; });
}

bool Watch::JustTold(uint64_t now) const {
	return std::ranges::any_of(told_, [&](const Ended& ended) { return ended.at && now - ended.at < JustMs; });
}

bool Watch::Claim(uint32_t id, bool asked, uint64_t now) {
	if (Told(id, now) && (!asked || ToldWithin(id, now, JustMs))) return false;
	Done(id, now);
	return true;
}

bool Watch::Due(uint64_t session, int level, bool fighting, uint64_t now) {
	if (!enemy_) return false;
	if (session != session_ || level != level_ || now - struck_ >= LongestMs) { enemy_.reset(); return false; }
	if (fighting || now < look_) return false;
	look_ = now + LookMs;
	return true;
}

std::optional<EntityModel::Entity> Watch::Seen(bool dead) {
	return dead ? std::exchange(enemy_, std::nullopt) : std::nullopt;
}
}
