#include "pack.h"

#include "monster_plate.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace D2RAccess::Pack {
namespace {
double Apart(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
bool Linked(const CollisionWorld::World& world, Position a, Position b) {
	return Apart(a, b) <= LinkDistance && EntityModel::LineOfSight(world, a, b); // the line only for those near enough
}
// CombatTarget::Rank's own measure: the walk, else the straight line.
double Measure(const Candidate& monster) { return monster.steps >= 0 ? static_cast<double>(monster.steps) : monster.distance; }
bool Reached(const Candidate& monster, const CombatTarget::Reach& reach) {
	return CombatTarget::Decide(monster, reach) != CombatTarget::Move::Unreachable;
}
template <class Range>
bool Has(const Range& ids, uint32_t id) { return std::ranges::find(ids, id) != ids.end(); }
}

int BossRank(const Entity& enemy) {
	if (enemy.enemy.boss) return 3;
	if (enemy.enemy.flags & MonsterPlate::FlagChampion) return 1;
	return enemy.enemy.important ? 2 : 0;
}

bool Counts(const Candidate& monster) {
	if (BossRank(monster.entity)) return true;
	if (monster.steps < 0 && !monster.sight) return false;
	return !monster.entity.immobile || monster.entity.enemy.ranged;
}

std::vector<std::vector<size_t>> Groups(const CollisionWorld::World& world, std::span<const Candidate> ranked) {
	std::vector<bool> taken(ranked.size());
	std::vector<std::vector<size_t>> packs, lone;
	for (size_t first = 0; first < ranked.size(); ++first) {
		if (taken[first] || !Counts(ranked[first])) continue;
		taken[first] = true;
		std::vector<size_t> group{first};
		for (size_t next = 0; next < group.size(); ++next)
			for (size_t other = first + 1; other < ranked.size(); ++other) {
				if (taken[other] || !Counts(ranked[other]) || !Linked(world, ranked[group[next]].entity.position, ranked[other].entity.position)) continue;
				taken[other] = true;
				group.push_back(other);
			}
		std::ranges::sort(group);
		(group.size() > 1 ? packs : lone).push_back(std::move(group));
	}
	packs.insert(packs.end(), lone.begin(), lone.end());
	return packs;
}

const CurrentTarget::Tracked* Members::Find(uint32_t id) const {
	for (const auto& member : list) if (member.entity.id == id) return &member;
	return nullptr;
}
bool Members::Lives(uint32_t id) const {
	const auto* member = Find(id);
	return member && member->loss == CurrentTarget::Loss::None;
}
size_t Members::Living() const {
	return static_cast<size_t>(std::ranges::count(list, CurrentTarget::Loss::None, &CurrentTarget::Tracked::loss));
}

namespace {
CurrentTarget::Tracked Follow(const Entity& entity, uint64_t now) {
	CurrentTarget::Tracked member;
	member.entity = entity;
	member.source = CurrentTarget::Source::Pack;
	member.chosenMs = member.seenMs = now;
	return member;
}
}

Members Start(std::span<const Candidate> ranked, const std::vector<size_t>& group, uint64_t now) {
	Members pack;
	for (size_t i = 0; i < ranked.size(); ++i) {
		if (std::ranges::find(group, i) != group.end()) pack.list.push_back(Follow(ranked[i].entity, now));
		else pack.apart.push_back({ranked[i].entity.id, ranked[i].entity.position});
	}
	return pack;
}

std::vector<uint32_t> Join(Members& pack, const CollisionWorld::World& world, std::span<const Candidate> ranked, uint64_t now) {
	std::vector<uint32_t> joined;
	for (bool grew = true; grew;) {
		grew = false;
		for (const auto& monster : ranked) {
			const uint32_t id = monster.entity.id;
			if (pack.Find(id) || !Counts(monster)) continue;
			const auto other = std::ranges::find(pack.apart, id, &Members::Other::id);
			if (other != pack.apart.end() && Apart(other->at, monster.entity.position) < CameOver) continue;
			const bool beside = std::ranges::any_of(ranked, [&](const Candidate& member) {
				return pack.Lives(member.entity.id) && Linked(world, member.entity.position, monster.entity.position); });
			if (!beside) continue;
			pack.list.push_back(Follow(monster.entity, now));
			joined.push_back(id);
			grew = true;
		}
	}
	return joined;
}

std::vector<Candidate> OnScreenLiving(const Members& pack, std::span<const Candidate> ranked) {
	std::vector<Candidate> among;
	std::ranges::copy_if(ranked, std::back_inserter(among), [&](const Candidate& monster) { return pack.Lives(monster.entity.id); });
	return among;
}

size_t Middle(std::span<const Candidate> among) {
	size_t best = 0, most = 0;
	double least = std::numeric_limits<double>::max();
	for (size_t i = 0; i < among.size(); ++i) {
		size_t near = 0;
		double total = 0;
		for (size_t j = 0; j < among.size(); ++j) {
			if (i == j) continue;
			const double apart = Apart(among[i].entity.position, among[j].entity.position);
			near += apart <= BlastDistance;
			total += apart;
		}
		if (i && (near < most || (near == most && (total > least || (total == least && among[i].entity.id > among[best].entity.id))))) continue;
		best = i;
		most = near;
		least = total;
	}
	return best;
}

namespace {
// The highest ranked of them `fits` lets through, ties to the nearest `middle`, then the lowest id.
template <class Range, class Of, class Fits>
const Entity* Best(const Range& range, Of of, Fits fits, Position middle) {
	const Entity* best = nullptr;
	for (const auto& each : range) {
		const Entity& entity = of(each);
		const int rank = BossRank(entity);
		if (!rank || !fits(each)) continue;
		if (best) {
			const int other = BossRank(*best);
			const double a = Apart(entity.position, middle), b = Apart(best->position, middle);
			if (rank < other || (rank == other && (a > b || (a == b && entity.id > best->id)))) continue;
		}
		best = &entity;
	}
	return best;
}
}

std::optional<uint32_t> Boss(const Members& pack) {
	Position middle{};
	double count = 0;
	for (const auto& member : pack.list) {
		if (member.loss != CurrentTarget::Loss::None) continue;
		middle.x += member.entity.position.x;
		middle.y += member.entity.position.y;
		++count;
	}
	if (!count) return std::nullopt;
	middle = {middle.x / count, middle.y / count};
	const Entity* boss = Best(pack.list, [](const CurrentTarget::Tracked& member) -> const Entity& { return member.entity; },
		[](const CurrentTarget::Tracked& member) { return member.loss == CurrentTarget::Loss::None; }, middle);
	return boss ? std::optional(boss->id) : std::nullopt;
}

std::optional<uint32_t> Aim(Frame frame, std::span<const Candidate> among, uint32_t current, const CombatTarget::Reach& reach,
	bool promoted, bool mayChange) {
	if (among.empty()) return std::nullopt;
	const Candidate* held = nullptr;
	for (const auto& monster : among) if (monster.entity.id == current) held = &monster;
	const bool holds = held && Reached(*held, reach);
	const Candidate* nearest = nullptr;
	for (const auto& monster : among)
		if (Reached(monster, reach)) { nearest = &monster; break; }
	if (frame == Frame::Nearest) {
		if (!holds) return nearest ? nearest->entity.id : held ? held->entity.id : among.front().entity.id;
		// Struck from where the character stands, it is not left for a nearer one.
		if (!mayChange || (!reach.ranged && CombatTarget::Decide(*held, reach) == CombatTarget::Move::Strike)) return current;
		return Measure(*held) - Measure(*nearest) >= NearerBy ? nearest->entity.id : current;
	}
	if (holds && !promoted) return current;
	const auto& middle = among[Middle(among)];
	if (const Entity* boss = Best(among, [](const Candidate& monster) -> const Entity& { return monster.entity; },
		[&](const Candidate& monster) { return Reached(monster, reach); }, middle.entity.position)) return boss->id;
	if (Reached(middle, reach)) return middle.entity.id;
	if (nearest) return nearest->entity.id;
	return held ? held->entity.id : middle.entity.id; // out of reach, all of them: one of them all the same
}

Position Spot(const CollisionWorld::World& world, std::span<const Candidate> among, size_t aim, double range) {
	const Position aimed = among[aim].entity.position;
	Position best = aimed;
	size_t most = 0;
	double nearest = std::numeric_limits<double>::max();
	for (const auto& around : among) {
		if (Apart(around.entity.position, aimed) > BlastDistance) continue;
		Position sum{};
		double count = 0;
		for (const auto& monster : among) {
			if (Apart(monster.entity.position, around.entity.position) > BlastDistance) continue;
			sum.x += monster.entity.position.x;
			sum.y += monster.entity.position.y;
			++count;
		}
		const Position spot{std::round(sum.x / count), std::round(sum.y / count)};
		const double off = Apart(spot, aimed);
		if (off > BlastDistance || Apart(world.player, spot) > range
			|| world.Cell(static_cast<int>(spot.x), static_cast<int>(spot.y), CollisionWorld::Layer::Terrain) != CollisionWorld::State::Open
			|| !EntityModel::LineOfSight(world, world.player, spot)) continue;
		const auto covered = static_cast<size_t>(std::ranges::count_if(among, [&](const Candidate& monster) {
			return Apart(monster.entity.position, spot) <= BlastDistance; }));
		if (covered < most || (covered == most && off >= nearest)) continue;
		best = spot;
		most = covered;
		nearest = off;
	}
	return best;
}

void Pass::Begin(uint64_t session, int level, std::optional<Position> at, const std::vector<uint32_t>& pack) {
	(void)spot_.Pressed(session, level, at);
	heard_ = {pack};
	at_ = 0;
}

std::optional<size_t> Pass::Step(uint64_t session, int level, std::optional<Position> at, const std::vector<std::vector<uint32_t>>& packs, int delta) {
	if (spot_.Pressed(session, level, at)) heard_.clear();
	if (packs.empty()) { heard_.clear(); return std::nullopt; }
	const auto begin = [&](size_t index) {
		heard_ = {packs[index]};
		at_ = 0;
		return index;
	};
	if (heard_.empty()) return begin(0);
	std::vector<std::optional<size_t>> present;
	for (const auto& heard : heard_) {
		std::optional<size_t> found;
		for (size_t i = 0; i < packs.size() && !found; ++i)
			if (std::ranges::any_of(packs[i], [&](uint32_t id) { return Has(heard, id); })) found = i;
		present.push_back(found);
	}
	const auto say = [&](size_t place, size_t index) {
		at_ = place;
		heard_[place] = packs[index];
		return index;
	};
	if (delta > 0) {
		if (!present[at_]) return begin(0);
		for (size_t i = at_ + 1; i < present.size(); ++i)
			if (present[i]) return say(i, *present[i]);
		for (size_t i = 0; i < packs.size(); ++i) {
			if (std::ranges::find(present, std::optional(i)) != present.end()) continue;
			heard_.emplace_back();
			return say(heard_.size() - 1, i);
		}
		return begin(0);
	}
	for (size_t i = at_; i-- > 0;)
		if (present[i]) return say(i, *present[i]);
	if (packs.size() == 1) return begin(0);
	heard_ = packs; // back past the first: as if all had been heard, and this were the last
	return say(packs.size() - 1, packs.size() - 1);
}
}
