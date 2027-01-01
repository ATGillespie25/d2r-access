#include "current_target.h"

#include "map_survey.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::CurrentTarget {
namespace {
using EntityModel::Kind;

double Apart(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
// Things that never move lie on the same spot when they differ by no more than this on an axis.
constexpr double SameSpot = 1;
bool OnSpot(Position a, Position b) { return std::abs(a.x - b.x) <= SameSpot && std::abs(a.y - b.y) <= SameSpot; }

// GUESS: looks nearer to each other than this count as one. How a thing that is there comes to be missed isn't known, and a
// fight looks as often as something changes, so a number of looks alone would be no time at all.
constexpr uint64_t MissMs = 200;

bool Alike(const Entity& a, const Entity& b) { return a.kind == b.kind && a.name == b.name && a.id != b.id; }

// Where a thing would be read if it were there: within the scanner's own bound, or for an enemy
// anywhere on screen, whose rooms are always loaded.
bool WouldBeSeen(const Entity& entity, Position player) {
	return Apart(player, entity.position) <= MapSurvey::Settings{}.forgetWithin
		|| (entity.kind == Kind::Enemy && CombatTarget::OnScreen(player, entity.position));
}

const Entity* Find(const Tracked& target, const std::vector<Entity>& list) {
	for (const auto& entity : list)
		if (Same(target.entity, entity)) return &entity;
	// An enemy of the same name is another enemy.
	if (target.entity.kind == Kind::Enemy) return nullptr;
	for (const auto& entity : list)
		if (EntityModel::Recreated(target.entity, entity)
			&& std::find(target.beside.begin(), target.beside.end(), entity.id) == target.beside.end()) return &entity;
	return nullptr;
}

const CombatTarget::Candidate* Find(const std::vector<CombatTarget::Candidate>& ranked, const Entity& enemy) {
	for (const auto& candidate : ranked)
		if (Same(candidate.entity, enemy)) return &candidate;
	return nullptr;
}
bool IsEnemy(const Tracked* target) { return target && target->entity.kind == Kind::Enemy; }
}

const char* Name(Source source) {
	switch (source) {
	case Source::Scanner: return "scanner";
	case Source::Step: return "tab";
	case Source::Pick: return "pick";
	case Source::Fight: return "attack";
	case Source::Use: return "use";
	case Source::Route: return "route";
	case Source::Pack: return "pack";
	}
	return "?";
}

bool Deliberate(Source source) { return source != Source::Fight && source != Source::Use; }

bool Same(const Entity& a, const Entity& b) {
	if (EntityModel::SameTarget(a, b)) return true;
	if (a.kind != b.kind) return false;
	// An exit's id is not its own: it is known by its place alone.
	if (a.kind != Kind::Exit && a.unit != Entity::NoUnit && a.unit == b.unit && a.id == b.id) return true;
	// The scanner's reading gives a townsperson or a kept quest object a place; a plain look does not.
	if (!a.placeId == !b.placeId) return false;
	return a.kind == Kind::Npc ? a.name == b.name : a.kind == Kind::Object && OnSpot(a.position, b.position);
}

void Observe(Tracked& target, const Reading& reading) {
	auto& entity = target.entity;
	const std::vector<Entity>* list = entity.kind == Kind::Item ? (reading.items ? &*reading.items : nullptr) : reading.things;
	if (!list) return;
	if (const Entity* found = Find(target, *list)) {
		Entity now = *found;
		if (!now.placeId) now.placeId = entity.placeId;
		// A place with no unit stays where it was chosen: a border at its crossing.
		if (now.unit == Entity::NoUnit && now.placeId && !now.questBoss && now.kind != Kind::Player) now.position = entity.position;
		entity = std::move(now);
		target.beside.clear();
		for (const auto& other : *list) if (Alike(entity, other)) target.beside.push_back(other.id);
		target.placed = true;
		target.seenMs = reading.now;
		target.loss = Loss::None;
		target.misses = 0;
		return;
	}
	if (entity.kind == Kind::Enemy && std::find(reading.dead.begin(), reading.dead.end(), entity.id) != reading.dead.end()) {
		target.loss = Loss::Dead;
		return;
	}
	// A place is there whether or not it is loaded; a friend is not gone, only somewhere else.
	const bool player = entity.kind == Kind::Player;
	if (target.loss != Loss::None || !target.placed || (!player && (entity.placeId || entity.unit == Entity::NoUnit))) return;
	if (!WouldBeSeen(entity, reading.player)) { target.misses = 0; return; }
	if (!reading.decisive && target.misses && reading.now - target.missedMs < MissMs) return;
	target.missedMs = reading.now;
	if (++target.misses < MapSurvey::Settings{}.missesBeforeForgetting && !reading.decisive) return;
	if (player) { target.placed = false; return; }
	target.loss = Loss::Missing;
	if (entity.kind != Kind::Enemy) return;
	for (const auto& other : *list)
		if (Alike(entity, other) && std::find(target.beside.begin(), target.beside.end(), other.id) == target.beside.end())
			target.namesake = other.id;
}

void Holder::Enter(uint64_t session, int level) {
	if (session != session_) { Clear(); session_ = session; level_ = level; return; }
	if (!level || level == level_) return;
	level_ = level;
	if (!target_) return;
	if (target_->entity.kind != Kind::Player) { Clear(); return; }
	target_->placed = false;
	target_->misses = 0;
}

void Holder::Choose(const Entity& entity, Source source, uint64_t now) {
	Tracked next;
	next.entity = entity;
	next.source = source;
	next.chosenMs = next.seenMs = now;
	if (Holds(entity)) next.beside = std::move(target_->beside);
	target_ = std::move(next);
}

void Holder::Promote(const std::vector<Entity>& things) {
	if (!target_ || !target_->entity.questBoss) return;
	const Entity* boss = nullptr;
	const auto place = target_->entity.position;
	for (const auto& entity : things)
		if (entity.kind == Kind::Enemy && entity.enemy.boss && (entity.name == target_->entity.name || OnSpot(entity.position, place))
			&& (!boss || Apart(entity.position, place) < Apart(boss->position, place))) boss = &entity;
	if (boss) Choose(*boss, target_->source, target_->chosenMs);
}

size_t Step(const std::vector<const Entity*>& things, const Tracked* from, int delta) {
	const auto size = static_cast<int>(things.size());
	if (from && from->loss == Loss::None)
		for (int i = 0; i < size; ++i)
			if (Same(from->entity, *things[static_cast<size_t>(i)])) return static_cast<size_t>((i + delta + size) % size);
	return 0;
}

Act ForUse(const Tracked* target) {
	if (!target) return Act::Nearest;
	if (target->loss != Loss::None) return Act::Lost;
	if (!target->placed) return Act::Nowhere;
	const auto& entity = target->entity;
	if (entity.questBoss || entity.mapLandmark || entity.doorway) return Act::Walk;
	switch (entity.kind) {
	case Kind::Enemy: return Act::Strike;
	case Kind::Player: case Kind::Room: return Act::Walk;
	// A way out that is no unit yet is walked to, and taken there as what it turns out to be.
	case Kind::Exit: return entity.unit == Entity::NoUnit ? Act::Walk : Act::Use;
	case Kind::Npc: case Kind::Object: case Kind::Item: case Kind::Corpse: return Act::Use;
	}
	return Act::Walk;
}

bool Usable(const Entity& entity) {
	return entity.unit != Entity::NoUnit && entity.kind != Kind::Enemy && entity.kind != Kind::Player && entity.kind != Kind::Room;
}

bool TakenUnasked(const Entity& entity) {
	return entity.unit != Entity::NoUnit && (entity.kind == Kind::Item || (entity.kind == Kind::Object && entity.container));
}

bool Warps(const Entity& entity) { return entity.kind == Kind::Exit && entity.category != EntityModel::Category::Waypoint; }

bool DoneOnArrival(const Entity& entity) {
	return entity.unit == Entity::NoUnit && !entity.questBoss && entity.kind != Kind::Player && entity.kind != Kind::Enemy;
}

bool ArrivalTakesOver(const Tracked* target, const std::optional<Entity>& goal, uint64_t walkBeganMs) {
	if (!target || target->loss != Loss::None) return true;
	return !(goal && Same(*goal, target->entity)) && target->chosenMs <= walkBeganMs;
}

void Attack::Nearest(Aim& aim, Holder& holder, const std::vector<CombatTarget::Candidate>& ranked, uint64_t now) {
	if (ranked.empty()) return;
	aim.at = &ranked.front();
	aim.chosen = true;
	foe_.emplace();
	foe_->entity = aim.at->entity;
	foe_->source = Source::Fight;
	foe_->chosenMs = foe_->seenMs = now;
	if (!holder.Get() || IsEnemy(holder.Get())) holder.Choose(aim.at->entity, Source::Fight, now);
}

Aim Attack::Press(Holder& holder, Reading reading, const std::vector<CombatTarget::Candidate>& ranked, bool nearestAfterKill) {
	reading.decisive = true;
	holder.Observe(reading);
	if (reading.things) holder.Promote(*reading.things);
	const auto before = std::exchange(foe_, std::nullopt);
	Aim aim;
	if (const auto* target = holder.Get(); IsEnemy(target)) {
		if (target->loss != Loss::None) {
			aim.loss = target->loss;
			aim.lost = target->entity;
			holder.Clear();
			aim.stop = !nearestAfterKill;
			if (aim.stop) return aim;
		} else {
			foe_ = *target;
			aim.at = Find(ranked, target->entity);
			if (aim.at) return aim;
			// What the player pointed at is never swapped for another; what a key took by itself may be.
			if (ranked.empty() || Deliberate(target->source)) {
				aim.away = target->entity;
				return aim;
			}
		}
	}
	Nearest(aim, holder, ranked, reading.now);
	// Beside a target that is no enemy every press picks anew: the same enemy again is not named again.
	if (aim.at && before && !IsEnemy(holder.Get()) && Same(before->entity, aim.at->entity)) aim.chosen = false;
	return aim;
}

Aim Attack::Hold(Holder& holder, const Reading& reading, const std::vector<CombatTarget::Candidate>& ranked, bool nearestAfterKill) {
	holder.Observe(reading);
	if (IsEnemy(holder.Get())) foe_ = *holder.Get();
	else if (foe_) Observe(*foe_, reading);
	Aim aim;
	if (foe_ && foe_->loss == Loss::None) {
		aim.at = Find(ranked, foe_->entity);
		if (!aim.at) {
			aim.wait = foe_->misses > 0;
			if (!aim.wait) aim.away = foe_->entity;
		}
		return aim;
	}
	if (foe_) {
		aim.loss = foe_->loss;
		aim.lost = foe_->entity;
		if (holder.Holds(foe_->entity)) holder.Clear();
		foe_.reset();
		aim.stop = !nearestAfterKill;
		if (aim.stop) return aim;
	}
	Nearest(aim, holder, ranked, reading.now);
	return aim;
}
}
