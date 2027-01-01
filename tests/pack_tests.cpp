// The pure part of packs (pack.h, pack_words.h): who stands together, who joins and who stays, the boss and the aim,
// the spot of a skill over an area, the pass and the words.
#include "level_fixture.h"
#include "monster_plate.h"
#include "pack.h"
#include "pack_words.h"
#include "test_support.h"

#include <cmath>
#include <string>
#include <vector>

using namespace D2RAccess;
using namespace LevelFixture;
using CombatTarget::Candidate;
using CurrentTarget::Loss;
using EntityModel::Entity;
using Pack::Frame;
using CollisionWorld::Position;

namespace {
const Position Start{Left + 100.5, Top + 100.5};
constexpr CombatTarget::Reach Far{true, CombatTarget::RangedReach, std::nullopt}, Blow{false, 3, std::nullopt};
enum class Kind { Plain, Champion, Unique, Boss };

Candidate At(uint32_t id, double x, double y = 0, Kind kind = Kind::Plain, const char* name = "Fallen") {
	Candidate monster;
	monster.entity.id = id;
	monster.entity.kind = EntityModel::Kind::Enemy;
	monster.entity.name = name;
	monster.entity.position = {Start.x + x, Start.y + y};
	monster.entity.unit = 1;
	monster.entity.enemy.important = kind != Kind::Plain;
	monster.entity.enemy.boss = kind == Kind::Boss;
	if (kind == Kind::Champion) monster.entity.enemy.flags = MonsterPlate::FlagChampion;
	monster.entity.enemy.rank = kind == Kind::Champion ? "Champion" : kind == Kind::Plain ? "" : "Unique";
	monster.distance = std::hypot(x, y);
	monster.steps = static_cast<int>(monster.distance);
	monster.sight = true;
	monster.apart = static_cast<int>(monster.distance);
	return monster;
}
Level level;
CollisionWorld::World World() {
	auto world = level.Loaded(Start, Down);
	world.player = Start;
	return world;
}
void Wall(int x, int y0, int y1) {
	level.Fill(static_cast<int>(Start.x) + x, static_cast<int>(Start.y) + y0, static_cast<int>(Start.x) + x, static_cast<int>(Start.y) + y1, 0x0001);
}
std::vector<std::vector<uint32_t>> Groups(const std::vector<Candidate>& ranked) {
	std::vector<std::vector<uint32_t>> ids;
	for (const auto& group : Pack::Groups(World(), ranked)) {
		ids.emplace_back();
		for (const size_t i : group) ids.back().push_back(ranked[i].entity.id);
	}
	return ids;
}
using Ids = std::vector<std::vector<uint32_t>>;

void WhoStandsTogether() {
	level = {};
	Check(Groups({At(1, 10), At(2, 18)}) == Ids{{1, 2}}, "a gap of 8 is one pack");
	Check(Groups({At(1, 10), At(2, 19)}) == Ids{{1}, {2}}, "a gap of 9 is two");
	Check(Groups({At(1, 10), At(2, 17), At(3, 24)}) == Ids{{1, 2, 3}}, "joining goes on from one to the next");
	Check(Groups({At(1, 5), At(2, 20), At(3, 25)}) == Ids{{2, 3}, {1}}, "a lone monster comes after a farther pack");
	Wall(13, -10, 10);
	Check(Groups({At(1, 10), At(2, 16)}) == Ids{{1}, {2}}, "a wall between them parts them");
	level = {};
	auto hidden = At(2, 14, 0, Kind::Unique);
	hidden.steps = -1;
	hidden.sight = false;
	auto lost = At(3, 16);
	lost.steps = -1;
	lost.sight = false;
	auto nest = At(4, 12);
	nest.entity.immobile = true;
	Check(Groups({At(1, 10), nest, hidden, lost}) == Ids{{1, 2}}, "what can't be reached or seen is left out, and an immobile one that does not shoot; a boss is not");
	nest.entity.enemy.ranged = true;
	Check(Groups({At(1, 10), nest}) == Ids{{1, 4}}, "one that shoots counts");
}

Pack::Members Of(const std::vector<Candidate>& ranked, size_t group = 0) {
	return Pack::Start(ranked, Pack::Groups(World(), ranked)[group], 0);
}
void Observe(Pack::Members& pack, const std::vector<Candidate>& ranked, const std::vector<uint32_t>& dead = {}) {
	std::vector<Entity> things;
	for (const auto& monster : ranked) things.push_back(monster.entity);
	for (auto& member : pack.list) CurrentTarget::Observe(member, {0, Start, &things, std::nullopt, dead, true});
}

void WhoBelongs() {
	level = {};
	const std::vector<Candidate> press{At(1, 10), At(2, 13), At(3, 25)};
	auto pack = Of(press);
	Check(pack.list.size() == 2 && pack.apart.size() == 1 && pack.apart[0].id == 3, "the one apart is kept as such");
	auto over = pack;
	Check(Pack::Join(over, World(), std::vector<Candidate>{At(1, 10), At(2, 13), At(3, 16)}, 0) == std::vector<uint32_t>{3}, "the one apart joins once it has come over");
	auto later = std::vector<Candidate>{At(1, 15), At(2, 19), At(3, 25), At(5, 42)};
	Check(Pack::Join(pack, World(), later, 0) == std::vector<uint32_t>{}, "the one that stands where it stood does not join, near as the pack comes to it, nor does a newcomer far off");
	later = {At(1, 10), At(2, 13), At(4, 20), At(5, 27)};
	Check(Pack::Join(pack, World(), later, 0) == std::vector<uint32_t>{4, 5}, "newcomers join who stand with a member, and with one just joined");
	later = {At(1, 10)};
	Observe(pack, later, {2});
	Check(pack.Find(2)->loss == Loss::Dead && pack.Living() == 1, "dead at once; 4 and 5, not in sight where they would be, are lost");
	later = {At(1, 10), At(2, 13)};
	Observe(pack, later);
	Check(pack.Lives(2), "raised under the same id it is a member again");
	auto away = Of(press);
	std::vector<Entity> things{press[0].entity};
	for (auto& member : away.list) CurrentTarget::Observe(member, {0, {Start.x + 200, Start.y}, &things, std::nullopt, {}, true});
	Check(away.Lives(2), "off the screen it stays a member");
}

void TheBossAndTheAim() {
	level = {};
	Check(Pack::BossRank(At(1, 0, 0, Kind::Boss).entity) > Pack::BossRank(At(1, 0, 0, Kind::Unique).entity)
		&& Pack::BossRank(At(1, 0, 0, Kind::Unique).entity) > Pack::BossRank(At(1, 0, 0, Kind::Champion).entity)
		&& Pack::BossRank(At(1, 0, 0, Kind::Champion).entity) > Pack::BossRank(At(1, 0).entity), "true boss, unique, champion, the rest");
	const std::vector<Candidate> crowd{At(1, 10), At(2, 13), At(3, 15), At(4, 22)};
	Check(crowd[Pack::Middle(crowd)].entity.id == 2, "the middle one has the most about it and the least way to the rest");
	auto boss = std::vector<Candidate>{At(1, 10, 0, Kind::Champion), At(2, 13), At(3, 15, 0, Kind::Unique)};
	Check(*Pack::Aim(Frame::Boss, boss, 0, Far, false, false) == 3, "the unique before the champion");
	Check(*Pack::Aim(Frame::Boss, {std::vector<Candidate>{At(5, 10, 0, Kind::Champion), At(2, 13), At(3, 16, 0, Kind::Champion)}}, 0, Far, false, false) == 3,
		"of two champions as near the middle, the lower id");
	Check(*Pack::Boss(Of(boss)) == 3, "and it is the pack's boss");
	const std::vector<Candidate> succession{boss[0], boss[1]};
	Check(*Pack::Aim(Frame::Boss, succession, 3, Far, false, false) == 1, "the boss down, the next in rank follows");
	auto moved = std::vector<Candidate>{At(1, 10), At(2, 30), At(3, 32)};
	Check(*Pack::Aim(Frame::Boss, moved, 1, Far, false, true) == 1, "the aim is kept while the crowd moves");
	auto walled = boss;
	walled[2].steps = -1;
	walled[2].sight = false;
	Check(*Pack::Aim(Frame::Boss, walled, 0, Far, false, false) == 1, "a boss out of reach: the next best");
	Check(*Pack::Aim(Frame::Boss, boss, 1, Far, false, false) == 1, "and that stand-in is kept until it is down");
	Check(*Pack::Aim(Frame::Boss, boss, 1, Far, true, false) == 3, "unless a boss of a higher rank joins");
	auto none = walled;
	for (auto& monster : none) { monster.steps = -1; monster.sight = false; }
	Check(*Pack::Aim(Frame::Boss, none, 2, Far, false, false) == 2, "with none in reach the aim stays");
	Check(!Pack::Aim(Frame::Boss, std::vector<Candidate>{}, 2, Far, false, false), "with none on screen there is none");

	const auto near = [](double other) { return std::vector<Candidate>{At(2, other), At(1, 10)}; };
	Check(*Pack::Aim(Frame::Nearest, near(8), 1, Blow, false, true) == 1, "a gain of 2 does not turn Ctrl+B");
	Check(*Pack::Aim(Frame::Nearest, near(7), 1, Blow, false, true) == 2, "a gain of 3 does");
	Check(*Pack::Aim(Frame::Nearest, near(5), 1, Blow, false, false) == 1, "not with an order under way");
	Check(*Pack::Aim(Frame::Nearest, std::vector<Candidate>{At(2, 0.5), At(1, 2)}, 1, {false, 3, 2}, false, true) == 1, "never from one within the blow's reach");
	Check(*Pack::Aim(Frame::Nearest, std::vector<Candidate>{At(2, 8)}, 1, Blow, false, false) == 2, "one dead or gone: the nearest, margin or no");
}

void TheSpot() {
	level = {};
	auto world = World();
	const std::vector<Candidate> crowd{At(1, 10), At(2, 15), At(3, 18), At(4, 19)};
	const auto spot = Pack::Spot(world, crowd, 0, 24);
	Check(std::hypot(spot.x - crowd[0].entity.position.x, spot.y - crowd[0].entity.position.y) <= Pack::BlastDistance
		&& (spot.x != crowd[0].entity.position.x), "the spot lies toward the rest and covers the aimed one");
	const auto alone = Pack::Spot(world, std::vector<Candidate>{At(1, 10), At(2, 40)}, 0, 24);
	Check(alone.x == Start.x + 10 - 0.5 || std::abs(alone.x - (Start.x + 10)) < 1, "alone, at the monster");
	const auto far = Pack::Spot(world, std::vector<Candidate>{At(1, 30), At(2, 34)}, 0, 24);
	Check(far.x == Start.x + 30, "out of range: the monster's own place");
	level.Fill(static_cast<int>(Start.x) + 11, static_cast<int>(Start.y) - 20, static_cast<int>(Start.x) + 30, static_cast<int>(Start.y) + 20, 0x0001);
	const auto walled = Pack::Spot(World(), crowd, 0, 24);
	Check(walled.x == crowd[0].entity.position.x, "no spot on a wall: the monster's own place");
	level = {};
}

void ThePass() {
	Pack::Pass pass;
	std::vector<std::vector<uint32_t>> packs{{1, 2}, {3, 4}, {5}};
	const auto step = [&](int delta) { return *pass.Step(1, 2, Start, packs, delta); };
	Check(step(1) == 0 && step(1) == 1 && step(1) == 2 && step(1) == 0, "on through the packs, and round");
	Check(step(-1) == 2, "back past the first is the last");
	Check(step(-1) == 1, "and back again");
	packs = {{4}, {1, 2}, {5}};
	Check(step(1) == 2, "a pack half dead and moved is still the one that was said");
	pass.Begin(1, 2, Start, {5});
	Check(step(1) == 0, "after Ctrl+B the pass goes on from its pack");
	Check(*pass.Step(1, 2, Position{Start.x + 100, Start.y}, packs, 1) == 0, "a screen away it begins again");
	Check(!pass.Step(1, 2, Start, {}, 1), "no packs");
}

std::string Line(const std::vector<Candidate>& living, const Candidate* boss, bool atBoss) {
	std::vector<const Entity*> members;
	for (const auto& monster : living) members.push_back(&monster.entity);
	const auto words = PackWords::Of(members, boss ? &boss->entity : nullptr, atBoss, Strings::For(Strings::Language::enUS));
	return words ? words->rank + "|" + words->name + "|" + words->after : "one";
}
void TheWords() {
	const auto boss = At(9, 10, 0, Kind::Unique, "Bishibosh");
	const std::vector<Candidate> crowd{At(1, 5), boss, At(2, 12), At(3, 13, 0, Kind::Plain, "Zombie")};
	Check(Line(crowd, &boss, true) == "|Bishibosh, Fallen: 3|", "at the boss, the count leaves it out");
	Check(Line(crowd, &boss, false) == "|Fallen: 3|Bishibosh", "at another, the boss follows");
	Check(Line({At(1, 5), At(2, 6, 0, Kind::Plain, "Zombie"), At(3, 7, 0, Kind::Plain, "Zombie")}, nullptr, false) == "|Zombie: 3|", "no boss: everybody");
	Check(Line({At(1, 5, 0, Kind::Plain, "Zombie"), At(2, 6)}, nullptr, false) == "|Zombie: 2|", "ties by the nearest");
	const auto champion = At(9, 5, 0, Kind::Champion);
	Check(Line({champion, At(1, 6), At(2, 7), At(3, 8)}, &champion, true) == "Champion|Fallen: 4|", "a champion is one of the crowd");
	const auto named = At(9, 5, 0, Kind::Unique, "Fallen");
	Check(Line({named, At(1, 6)}, &named, true) == "Unique|Fallen: 2|", "so is a boss named as the crowd");
	Check(Line({boss}, &boss, true) == "one", "one alone is said as any monster");
}
}

int main() {
	WhoStandsTogether();
	WhoBelongs();
	TheBossAndTheAim();
	TheSpot();
	ThePass();
	TheWords();
	Passed();
	return 0;
}
