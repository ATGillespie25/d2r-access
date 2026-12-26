#include "ground_item_layout.h"
#include "skill_aim.h"
#include "test_support.h"

#include <cmath>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::SkillAim;

namespace {
constexpr int Size = 60;
constexpr int Attack = 0, FireBolt = 36, Teleport = TeleportAim::Skill, FrozenArmor = 40, Blizzard = 59, AmplifyDamage = 66, CorpseExplosion = 74, BloodOath = 378;

struct Map {
	Radar::World world;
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
		const Aim arrow = Choose(hop, {.arrow = up, .back = back, .away = true}, true);
		Check(arrow.go == Go::Way && arrow.way.y == -1, "a hop goes the way of the arrow held, target or none");
		const Aim away = Choose(hop, {.back = back, .away = true}, true);
		Check(away.go == Go::Way && away.way.x == 1, "else away, with that key held");
		Check(Choose(hop, {.away = true}, true).go == Go::NoFoes, "with nothing to get away from it does not go to the target");
		Check(Choose(hop, {}, true).go == Go::Target, "else to the target, whatever it is");
		Check(Choose(hop, {}, false).go == Go::NoTarget, "and with none it has nowhere to go");
	}
	for (const int fight : {Attack, FireBolt, Blizzard, AmplifyDamage, BloodOath}) {
		Check(Choose(fight, {}, false).go == Go::Fight, "a blow, a spell and a curse are for an enemy");
		Check(Choose(fight, {.arrow = up, .back = back, .away = true}, true).go == Go::Fight, "also with an arrow held, or while backing away");
	}
	for (const int strike : {SkillFacts::LeapAttack, SkillFacts::Whirlwind}) {
		Check(Choose(strike, {}, true).go == Go::Fight, "a blow that moves the player goes at the enemy");
		Check(Choose(strike, {.away = true}, true).go == Go::NoFoes, "with away held it never goes at one, also when none is known");
		Check(Choose(strike, {.arrow = up}, true).go == Go::Way && Choose(strike, {.back = back, .away = true}, true).go == Go::Way, "but the way pointed at, if one is");
	}
	Check(Choose(CorpseExplosion, {.arrow = up, .back = back, .away = true}, true).go == Go::Corpse, "a corpse skill goes to a corpse");
	Check(Choose(FrozenArmor, {.arrow = up, .back = back, .away = true}, true).go == Go::Here, "an armour is cast where the player stands");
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
	Spots();
	FreeToAct();
	Passed();
}
