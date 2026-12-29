#include "ground_item_layout.h"
#include "skill_aim.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::SkillAim;

namespace {
using EntityModel::Kind;
constexpr auto Foe = Kind::Enemy;
constexpr int Size = 60;
constexpr int Attack = 0, FireBolt = 36, Teleport = TeleportAim::Skill, FrozenArmor = 40, Blizzard = 59, AmplifyDamage = 66, CorpseExplosion = 74, BloodOath = 378;

struct Map {
	CollisionWorld::World world;
	Map() {
		world.player = {10, 30};
		world.walkingMask = 0x1C09;
		world.bodyPattern = 1;
		world.rooms.push_back({0, 0, Size, Size, std::vector<uint16_t>(Size * Size)});
	}
	void Column(int x) { for (int y = 0; y < Size; ++y) world.rooms[0].cells[static_cast<size_t>(y) * Size + x] = 1; }
};

void Choices() {
	const Position up{0, -1}, back{1, 0};
	for (const int hop : {Teleport, SkillFacts::Leap}) {
		const Aim arrow = Choose(hop, {.arrow = up, .back = back, .away = true}, Foe);
		Check(arrow.go == Go::Way && arrow.way.y == -1, "a hop goes the way of the arrow held, target or none");
		const Aim away = Choose(hop, {.back = back, .away = true}, Foe);
		Check(away.away && !arrow.away, "and only that way is one from the enemies");
		Check(away.go == Go::Way && away.way.x == 1, "else away, with that key held");
		Check(Choose(hop, {.away = true}, Foe).go == Go::NoFoes, "with nothing to get away from it does not go to the target");
		Check(Choose(hop, {}, Foe).go == Go::Target, "else to the target, whatever it is");
		Check(Choose(hop, {}, std::nullopt).go == Go::NoTarget, "and with none it has nowhere to go");
	}
	for (const int fight : {Attack, FireBolt, Blizzard, AmplifyDamage, BloodOath}) {
		Check(Choose(fight, {}, std::nullopt).go == Go::Fight, "a blow, a spell and a curse are for an enemy");
		Check(Choose(fight, {.arrow = up, .back = back, .away = true}, Foe).go == Go::Fight, "also with an arrow held, or while backing away");
	}
	for (const int strike : {SkillFacts::LeapAttack, SkillFacts::Whirlwind}) {
		Check(Choose(strike, {}, Foe).go == Go::Fight, "a blow that moves the player goes at the enemy");
		Check(Choose(strike, {.away = true}, Foe).go == Go::NoFoes, "with away held it never goes at one, also when none is known");
		Check(Choose(strike, {.arrow = up}, Foe).go == Go::Way && Choose(strike, {.back = back, .away = true}, Foe).go == Go::Way, "but the way pointed at, if one is");
	}
	Check(Choose(CorpseExplosion, {.arrow = up, .back = back, .away = true}, Foe).go == Go::Corpse, "a corpse skill goes to a corpse");
	Check(Choose(FrozenArmor, {.arrow = up, .back = back, .away = true}, Foe).go == Go::Here, "an armour is cast where the player stands");
}

// skills.txt: what a skill acts on, where the generated tables are silent.
void ThingsNeeded() {
	constexpr int Telekinesis = 43, Enchant = 52, IronGolem = 90, Taunt = 137, BladeSentinel = 257, DeathMark = 375, Consume = 381, Unsummon = 3;
	for (const Kind kind : {Kind::Enemy, Kind::Object, Kind::Item, Kind::Exit, Kind::Player})
		Check(Choose(Telekinesis, {}, kind).go == Go::Unit, "Telekinesis goes at the target, whatever it is");
	Check(Choose(Telekinesis, {}, std::nullopt).go == Go::NoTarget, "and not at the player's own feet");
	for (const int skill : {Taunt, DeathMark, BladeSentinel}) Check(Choose(skill, {}, std::nullopt).go == Go::Fight, "what is meant for an enemy finds one, target or none");
	Check(SkillFacts::RequiresEnemy(Taunt) && SkillFacts::RequiresEnemy(DeathMark) && SkillFacts::RequiresEnemy(BloodOath) && !SkillFacts::RequiresEnemy(FireBolt), "and with none about is not cast at all");
	Check(Choose(IronGolem, {}, Kind::Item).go == Go::Unit && Choose(IronGolem, {}, Foe).go == Go::NoTarget, "an iron golem is made of an item");
	Check(Choose(Enchant, {}, Kind::Player).go == Go::Unit && Choose(Enchant, {}, Foe).go == Go::Here && Choose(Enchant, {}, std::nullopt).go == Go::Here, "Enchant is for a friend chosen, else for the player");
	for (const int skill : {Consume, Unsummon}) Check(Choose(skill, {}, Foe).go == Go::NoTarget, "what needs a creature of one's own says so");
}

void Spots() {
	Map map;
	auto spot = Spot(map.world, {20, 30}, SpotReach, false);
	Check(spot && spot->x == 20 && spot->y == 30, "a place within reach is gone to");
	spot = Spot(map.world, {50, 30}, SpotReach, false);
	Check(spot && spot->x == 10 + SpotReach, "one farther off as far as the skill goes");
	Check(!Spot(map.world, {11, 30}, SpotReach, false), "one beside the player is no hop");
	map.Column(20);
	spot = Spot(map.world, {50, 30}, SpotReach, false);
	Check(spot && spot->x == 26, "a leap goes over a wall");
	spot = Spot(map.world, {50, 30}, SpotReach, true);
	Check(spot && spot->x < 20, "a whirl stops before it");
	Map shut;
	for (int x = 11; x < Size; ++x) shut.Column(x);
	Check(!Spot(shut.world, {50, 30}, SpotReach, false), "no ground that way, no hop");
}

double Clearance(Position at, const std::vector<Position>& foes) {
	double least = 1e9;
	for (const Position& foe : foes) least = std::min(least, std::hypot(foe.x - at.x, foe.y - at.y));
	return least;
}

void Escapes() {
	constexpr int Wide = 140;
	const Position east{1, 0};
	CollisionWorld::World world;
	world.player = {40, 70};
	world.walkingMask = 0x1C09;
	world.bodyPattern = 1;
	world.rooms.push_back({0, 0, Wide, Wide, std::vector<uint16_t>(Wide * Wide)});
	world.rooms[0].nearPlayer = true;
	const auto shut = [&](int x, int y) { world.rooms[0].cells[static_cast<size_t>(y) * Wide + x] = 1; };
	const std::vector<Position> behind{{30, 70}, {32, 74}};

	auto spot = Escape(world, Teleport, east, behind, 1);
	Check(spot && spot->x == 40 + TeleportAim::AxisReach && spot->y == 70, "with nobody there a hop away goes as far as it can");
	std::vector<Position> foes = behind;
	foes.push_back({88, 70}); // a pack off the screen, where the hop would land
	spot = Escape(world, Teleport, east, foes, 1);
	Check(spot && Clearance(*spot, foes) >= FoeNear && spot->x > 60, "a pack at the far end is not hopped into: beside it or short of it");
	for (int y = 0; y < Wide; ++y) if (y < 66 || y > 74) for (int x = 41; x < Wide; ++x) shut(x, y);
	spot = Escape(world, Teleport, east, foes, 1);
	Check(spot && Clearance(*spot, foes) >= FoeNear && spot->x < 70 && spot->x > 60, "in a corridor the hop is shorter");
	foes.push_back({60, 70});
	foes.push_back({75, 70});
	spot = Escape(world, Teleport, east, foes, 1);
	Check(spot && spot->x > 40, "with an enemy near every landing it still goes");
	double most = 0;
	for (int x = 43; x <= 88; ++x) for (int y = 60; y <= 80; ++y) if (TeleportAim::Lands(world, x, y)) most = std::max(most, Clearance({static_cast<double>(x), static_cast<double>(y)}, foes));
	Check(std::abs(Clearance(*spot, foes) - most) < 1e-6, "to the one farthest from them");
	Check(!Escape(world, Teleport, east, behind, TeleportAim::TeleportRefused), "a level that lets no Teleport has no landing");
	Check(!Escape(world, Teleport, {0, -1}, behind, 1) || Escape(world, Teleport, {0, -1}, behind, 1)->y < 70, "it never goes back past the player");

	for (const int skill : {SkillFacts::Leap, SkillFacts::LeapAttack, SkillFacts::Whirlwind}) {
		spot = Escape(world, skill, east, behind, 0);
		Check(spot && spot->x == 40 + SpotReach, "a leap away goes as far as leaps do, on any level");
		spot = Escape(world, skill, east, {{30, 70}, {62, 70}}, 0);
		Check(spot && spot->x > 42 && spot->x < 56, "and lands short of an enemy ahead");
	}
	for (int y = 0; y < Wide; ++y) shut(48, y);
	spot = Escape(world, SkillFacts::Leap, east, behind, 0);
	Check(spot && spot->x > 48, "a leap crosses a wall");
	spot = Escape(world, SkillFacts::Whirlwind, east, behind, 0);
	Check(spot && spot->x < 48, "a whirl does not");
}

// The single blow, and a key's first cast, wait for the character to be free (docs/skill-hotkeys.md).
void FreeToAct() {
	using namespace GroundItemLayout;
	for (const uint32_t mode : {Neutral, Walk, Run, TownNeutral, TownWalk}) Check(!Busy(mode), "standing or walking, an order is taken");
	for (const uint32_t mode : {Attack1, Attack2, Cast, Throw, Kick, Special1, Special4, Sequence}) Check(Busy(mode) && Acts(mode), "in the middle of a blow it is lost");
	for (const uint32_t mode : {HitRecovery, Block, KnockedBack}) Check(Busy(mode) && !Acts(mode), "being hit it is lost too, and that is no blow of the player's");
	Check(Busy(Death) && Busy(Dead), "the dead take none");
}
}

int main() {
	Choices();
	ThingsNeeded();
	Spots();
	Escapes();
	FreeToAct();
	Passed();
}
