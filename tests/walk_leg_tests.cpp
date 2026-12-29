#include "walk_leg.h"

#include "level_fixture.h"
#include "level_memory.h"
#include "play_scene.h"
#include "test_support.h"
#include "walk_orders.h"

#include <vector>

// A walk as the walks and W share it, over a loaded floor, with orders the game takes or drops.
using namespace D2RAccess;
using namespace LevelFixture;
using Radar::Position;
using BodyState::Body;
using WalkLeg::Progress;

namespace {
std::vector<Position> orders, refusals, spared;
constexpr uint64_t UpdateMs = 50, LookMs = 200;
}

namespace D2RAccess::Play { int Steps(const Navigation::Grid&, Position, int) { return 0; } }
namespace D2RAccess::LevelMemory {
const LevelRoute::Memory* Remember(const Lifecycle&, const Radar::World&) { return nullptr; }
const RoomGraph::Graph* Rooms(const Lifecycle&, const Radar::World&) { return nullptr; }
bool CutOff(const Lifecycle&, const Radar::World&, const EntityRadar::Entity&, const std::optional<LevelRoute::Area>&) { return false; }
LevelRoute::Way PlanWay(const LevelRoute::Memory&, Position, const LevelRoute::Area&, int) { return {}; }
LevelRoute::Way PlanWay(const LevelRoute::Memory&, Position, Position, int, int) { return {}; }
bool PadWay(const Lifecycle&, const Radar::World&, const EntityRadar::Entity&, LevelRoute::Pad&) { return false; }
std::optional<EntityRadar::Entity> PadThing(const Lifecycle&, const std::vector<EntityRadar::Entity>&, const LevelRoute::Pad&) { return std::nullopt; }
size_t NoteRefusal(const Radar::World&, Position order, uint64_t, const std::vector<Position>* living) {
	spared = living ? *living : std::vector<Position>{};
	refusals.push_back(order);
	return 1;
}
size_t Refusals() { return refusals.size(); }
}
namespace D2RAccess::WalkOrders {
bool Order(By, const Lifecycle&, const Radar::World&, Position order, uint64_t) { orders.push_back(order); return true; }
void LogStall(const Radar::World&, Position) {}
}

namespace {
Play::Scene At(Position player) {
	Play::Scene scene;
	scene.world = Level{}.Loaded(player, Down);
	return scene;
}
EntityRadar::Entity Thing(Position at) {
	EntityRadar::Entity thing;
	thing.id = 7;
	thing.kind = EntityRadar::Kind::Object;
	thing.position = at;
	return thing;
}
// Updates from `from` on with the character about `body`, standing where it is; stops at the first answer but Going.
Progress Pass(WalkLeg::Walk& walk, const Play::Scene& scene, const EntityRadar::Entity& target, Body body, uint64_t from, uint64_t until, uint64_t& now) {
	for (now = from; now < until; now += UpdateMs) {
		walk.Attend(body, false, now);
		if (now % LookMs) continue;
		if (const auto progress = walk.Advance({}, scene, target, 3, std::nullopt, Radar::Layer::Terrain, now); progress != Progress::Going) return progress;
	}
	return Progress::Going;
}

void OrdersDroppedMidBlow() {
	const auto scene = At({Left + 20.0, Top + 20.0});
	const auto target = Thing({Left + 120.0, Top + 20.0});
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	uint64_t now = 0;
	(void)Pass(walk, scene, target, Body::Standing, 1000, 1050, now);
	Check(orders.size() == 1, "fixture: the walk gives its first order");
	Check(Pass(walk, scene, target, Body::Acting, 1050, 9000, now) == Progress::Going, "eight seconds of blows do not block a walk");
	Check(orders.size() == 1 && refusals.empty(), "no order is given in the middle of one, and no ground is blamed");
	(void)Pass(walk, scene, target, Body::Standing, 9000, 9050, now);
	Check(orders.size() == 2, "the order is given again as soon as the character is free");
	Check(Pass(walk, scene, target, Body::Standing, 9050, 20000, now) == Progress::Blocked, "a character free to act that does not move is blocked");
	Check(now - 9000 >= 2000 && now - 9000 <= 2400, "after the full patience");
	Check(walk.Reroute(scene, now) && refusals.size() == 1, "and then the ground is blamed");
}

// 2026-12-27: a walk to a cow stood at one spot for 13 seconds, was planned again twice, and said nothing.
void StuckAtOneSpot() {
	refusals.clear();
	const auto target = Thing({Left + 120.0, Top + 20.0});
	const auto scene = At({Left + 20.0, Top + 20.0}), beside = At({Left + 21.0, Top + 21.0}), farther = At({Left + 40.0, Top + 20.0});
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	uint64_t now = 0;
	Check(Pass(walk, scene, target, Body::Standing, 1000, 9000, now) == Progress::Blocked && now <= 3400, "stuck, as is known within about two seconds");
	Check(walk.Reroute(scene, now), "another way is tried");
	const uint64_t second = now + LookMs;
	Check(Pass(walk, beside, target, Body::Standing, second, second + 9000, now) == Progress::Blocked && now - second <= 2400, "stuck there again as soon");
	Check(!walk.Reroute(beside, now) && refusals.size() == 2, "it is given up, and what the ground refused is kept for the next press");
	walk.Stop();
	walk.Start(WalkOrders::By::Walk);
	for (const auto& at : {scene, farther, scene}) {
		(void)Pass(walk, at, target, Body::Standing, now + LookMs, now + 9000, now);
		Check(walk.Reroute(at, now), "each new spot on the way is worth another try");
	}
	(void)Pass(walk, farther, target, Body::Standing, now + LookMs, now + 9000, now);
	Check(!walk.Reroute(farther, now), "but not without end");
}

// The step up to a townsperson just out of reach takes a tenth of a second, and the next look came after two.
void ThereBetweenLooks() {
	const auto scene = At({Left + 20.0, Top + 20.0});
	const auto target = Thing({Left + 30.0, Top + 20.0});
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	Check(!walk.Reached({Left + 29.0, Top + 20.0}), "before the first look nothing is walked to");
	uint64_t now = 0;
	(void)Pass(walk, scene, target, Body::Standing, 1000, 1050, now);
	Check(!walk.Reached({Left + 25.0, Top + 20.0}) && walk.Reached({Left + 28.0, Top + 20.0}), "come within reach, it is worth a look");
	(void)Pass(walk, scene, target, Body::Acting, 1200, 1250, now);
	Check(!walk.Reached({Left + 28.0, Top + 20.0}), "but not in the middle of a blow, at every update");
	(void)Pass(walk, scene, target, Body::Standing, 1400, 1450, now);
	Check(walk.Reached({Left + 28.0, Top + 20.0}), "free again, it is");
	walk.Stop();
	Check(!walk.Reached({Left + 28.0, Top + 20.0}), "and a walk that ended has nowhere to be");
}

// After an enemy that backs off as fast as the character comes: a walk to a place would be given up as getting no nearer.
void Chased() {
	for (const bool chase : {true, false}) {
		WalkLeg::Walk walk;
		walk.Start(WalkOrders::By::Fight, chase);
		auto progress = Progress::Going;
		uint64_t now = 1000;
		for (double x = Left + 20.0; x < Left + 120.0 && progress == Progress::Going; x += 2, now += LookMs) {
			walk.Attend(Body::Moving, false, now);
			progress = walk.Advance({}, At({x, Top + 20.0}), Thing({x + 30.0, Top + 20.0}), 3, std::nullopt, Radar::Layer::Terrain, now);
		}
		Check(progress == (chase ? Progress::Going : Progress::Blocked), "an enemy that keeps its distance is no stall of a chase, and one of any other walk");
	}
}

// Who is told of to LevelMemory as gone in a moment.
void WhoIsSpared() {
	auto scene = At({Left + 20.0, Top + 20.0});
	auto monster = Thing({Left + 24.0, Top + 20.0}), barricade = Thing({Left + 26.0, Top + 20.0}), chest = Thing({Left + 28.0, Top + 20.0});
	monster.unit = barricade.unit = 1;
	barricade.immobile = true;
	chest.unit = 2;
	scene.entities = {monster, barricade, chest};
	const auto target = Thing({Left + 60.0, Top + 20.0});
	for (const bool fight : {true, false}) {
		WalkLeg::Walk walk;
		walk.Start(WalkOrders::By::Fight, true);
		uint64_t now = 0;
		(void)Pass(walk, scene, target, Body::Standing, 1000, 9000, now);
		(void)walk.Reroute(scene, now, fight);
		Check(fight ? spared.size() == 1 && spared[0].x == monster.position.x : spared.empty(), "a fight spares the ground under who walks, and nobody else's");
	}
}

void ArrivedMidBlow() {
	const auto scene = At({Left + 20.0, Top + 20.0});
	const auto target = Thing({Left + 21.0, Top + 20.0});
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	uint64_t now = 0;
	Check(Pass(walk, scene, target, Body::Acting, 1000, 2000, now) == Progress::Going, "at the thing in the middle of a blow, its use would be dropped");
	Check(Pass(walk, scene, target, Body::Standing, 2000, 3000, now) == Progress::Arrived, "it has arrived once the character is free");
}
}

int main() {
	OrdersDroppedMidBlow();
	ArrivedMidBlow();
	StuckAtOneSpot();
	ThereBetweenLooks();
	Chased();
	WhoIsSpared();
	Passed();
	return 0;
}
