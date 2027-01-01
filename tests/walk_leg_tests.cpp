#include "walk_leg.h"

#include "level_fixture.h"
#include "level_memory.h"
#include "play_scene.h"
#include "test_support.h"
#include "walk_orders.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

// A walk as the walks and W share it, over a loaded floor, with orders the game takes or drops.
using namespace D2RAccess;
using namespace LevelFixture;
using CollisionWorld::Position;
using BodyState::Body;
using WalkLeg::Progress;

namespace {
std::vector<Position> orders, refusals, spared;
constexpr uint64_t UpdateMs = 50, LookMs = 200;
}

namespace D2RAccess::Play {
int Steps(const Navigation::Grid&, Position, int) { return 0; }
int UseSteps(const Navigation::Grid&, const EntityModel::Entity&, const std::vector<Position>&) { return 0; }
}
namespace D2RAccess::LevelMemory {
const LevelRoute::Memory* Remember(const Lifecycle&, const CollisionWorld::World&) { return nullptr; }
const RoomGraph::Graph* Rooms(const Lifecycle&, const CollisionWorld::World&) { return nullptr; }
bool CutOff(const Lifecycle&, const CollisionWorld::World&, const EntityModel::Entity&, const std::optional<LevelRoute::Area>&) { return false; }
LevelRoute::Way PlanWay(const LevelRoute::Memory&, Position, const LevelRoute::Area&, int) { return {}; }
LevelRoute::Way PlanWay(const LevelRoute::Memory&, Position, Position, int, int) { return {}; }
bool PadWay(const Lifecycle&, const CollisionWorld::World&, const EntityModel::Entity&, LevelRoute::Pad&) { return false; }
std::optional<EntityModel::Entity> PadThing(const Lifecycle&, const std::vector<EntityModel::Entity>&, const LevelRoute::Pad&) { return std::nullopt; }
size_t NoteRefusal(const CollisionWorld::World&, Position order, uint64_t, const std::vector<Position>* living) {
	spared = living ? *living : std::vector<Position>{};
	refusals.push_back(order);
	return 1;
}
size_t Refusals() { return refusals.size(); }
}
namespace D2RAccess::WalkOrders {
bool Order(By, const Lifecycle&, const CollisionWorld::World&, Position order, uint64_t) { orders.push_back(order); return true; }
void LogStall(const CollisionWorld::World&, Position) {}
}

namespace {
Play::Scene At(Position player) {
	Play::Scene scene;
	scene.world = Level{}.Loaded(player, Down);
	return scene;
}
EntityModel::Entity Thing(Position at) {
	EntityModel::Entity thing;
	thing.id = 7;
	thing.kind = EntityModel::Kind::Object;
	thing.position = at;
	return thing;
}
// Updates from `from` on with the character about `body`, standing where it is; stops at the first answer but Going.
Progress Pass(WalkLeg::Walk& walk, const Play::Scene& scene, const EntityModel::Entity& target, Body body, uint64_t from, uint64_t until, uint64_t& now) {
	for (now = from; now < until; now += UpdateMs) {
		walk.Attend(body, false, now);
		if (now % LookMs) continue;
		if (const auto progress = walk.Advance({}, scene, target, 3, std::nullopt, WalkLeg::Round::Standing, now); progress != Progress::Going) return progress;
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
	Check(!walk.TakeRerouted(), "a walk that is only blocked asks for no look");
	Check(walk.Reroute(scene, now), "another way is tried");
	Check(walk.TakeRerouted() && !walk.TakeRerouted(), "and its first step asks for one, once");
	const uint64_t second = now + LookMs;
	Check(Pass(walk, beside, target, Body::Standing, second, second + 9000, now) == Progress::Blocked && now - second <= 2400, "stuck there again as soon");
	Check(!walk.Reroute(beside, now) && refusals.size() == 2, "it is given up, and what the ground refused is kept for the next press");
	Check(!walk.TakeRerouted(), "a walk given up asks for none");
	walk.Stop();
	walk.Start(WalkOrders::By::Walk);
	for (const auto& at : {scene, farther, scene}) {
		(void)Pass(walk, at, target, Body::Standing, now + LookMs, now + 9000, now);
		Check(walk.Reroute(at, now), "each new spot on the way is worth another try");
	}
	(void)Pass(walk, farther, target, Body::Standing, now + LookMs, now + 9000, now);
	Check(!walk.Reroute(farther, now), "but not without end");
}

// What an update asks of a walk between two looks (LookDue).
void BetweenLooks() {
	const auto scene = At({Left + 20.0, Top + 20.0});
	auto target = Thing({Left + 60.0, Top + 20.0});
	target.unit = 1;
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	Check(!walk.Toward() && !walk.OrderFrom(), "before the first look nothing is walked to, and no order waits its time");
	uint64_t now = 0;
	(void)Pass(walk, scene, target, Body::Standing, 1000, 1050, now);
	Check(walk.Toward() && walk.Toward()->unit == 1 && walk.Toward()->id == target.id, "then the thing is known");
	Check(walk.OrderFrom() == 1000 + AutoWalk::Settings{}.unstartedMs, "and from when on it may be ordered again");
	walk.Stop();
	Check(!walk.Toward() && !walk.OrderFrom(), "a walk that ended has nowhere to be");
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
			progress = walk.Advance({}, At({x, Top + 20.0}), Thing({x + 30.0, Top + 20.0}), 3, std::nullopt, WalkLeg::Round::Standing, now);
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

// ---- who stands in the way ----

constexpr uint16_t Wall = 1, Monster = 0x1100, Player = 0x1080, Pet = 0x2100;
struct Cell { int x, y; uint16_t flags; };

// Open floor round a place, with what is on it.
struct Ground {
	Position middle;
	std::vector<Cell> cells;
	int half = 100;
	CollisionWorld::World World(Position player) const {
		CollisionWorld::World world;
		world.session = world.level = 9;
		world.player = player;
		world.bodyPattern = 1;
		world.walkingMask = PlayerPath;
		const int x = static_cast<int>(middle.x) - half, y = static_cast<int>(middle.y) - half, side = 2 * half + 1;
		CollisionWorld::RoomGrid room{x, y, side, side, std::vector<uint16_t>(static_cast<size_t>(side) * side, 0)};
		const auto stamp = [&](int cx, int cy, int flags) {
			auto& cell = room.cells[static_cast<size_t>(cy - y) * side + (cx - x)];
			cell = static_cast<uint16_t>(cell | flags);
		};
		for (const auto& cell : cells) {
			stamp(cell.x, cell.y, cell.flags);
			if (cell.flags == Wall) continue;
			// The arms carry the footprint without the marker (docs/collision-semantics.md).
			for (const auto& [dx, dy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) stamp(cell.x + dx, cell.y + dy, cell.flags & 0x2180);
		}
		world.rooms.push_back(std::move(room));
		return world;
	}
	void Line(int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) cells.push_back({x, y, Wall}); }
};

struct Walked {
	Progress end = Progress::Going;
	Position at;
	int into = 0; // orders whose straight line leads through somebody
	double steps = 0;
	uint64_t ms = 0;
};
uint64_t ticks = 1'000'000;
constexpr auto Still = [](uint64_t) {};
constexpr auto Standing = WalkLeg::Round::Standing;

// Runs where it is ordered, and stands where the game would not let it on. `live` moves the others, once an update.
template <class Live>
Walked Go(Ground& ground, Position from, const EntityModel::Entity& target, WalkLeg::Round round, Live live) {
	ticks += 100'000;
	Walked walked{.at = from};
	for (int i = 0; i < 3; ++i) WalkLeg::Watch(ground.World(from), ticks += 500); // as in play, before the key
	WalkLeg::Walk walk;
	walk.Start(WalkOrders::By::Walk);
	orders.clear();
	Position begin = from, to = from;
	double run = 0; // since the last order
	constexpr double Pace = 0.45; // subtiles an update: nine a second
	for (const uint64_t begun = ticks; ticks - begun < 30'000; ticks += UpdateMs) {
		live(ticks - begun);
		const auto world = ground.World(walked.at);
		bool moved = false;
		// Cell by cell along the line, as AutoWalk::Straight tries it.
		if (const double way = std::hypot(to.x - begin.x, to.y - begin.y); run < way) {
			const double next = std::min(run + Pace, way), cells = std::max(std::abs(to.x - begin.x), std::abs(to.y - begin.y));
			const double along = std::round(cells * next / way) / cells;
			const Position cell{begin.x + std::round((to.x - begin.x) * along), begin.y + std::round((to.y - begin.y) * along)};
			const bool same = cell.x == walked.at.x && cell.y == walked.at.y;
			if (same || world.Body(static_cast<int>(cell.x), static_cast<int>(cell.y)) == CollisionWorld::State::Open) {
				walked.steps += next - run;
				run = next;
				walked.at = cell;
				moved = true;
			}
		}
		walked.ms = ticks - begun;
		walk.Attend(moved ? Body::Moving : Body::Standing, false, ticks);
		if (walked.ms % LookMs) continue;
		Play::Scene scene;
		scene.world = ground.World(walked.at);
		const auto given = orders.size();
		walked.end = walk.Advance({}, scene, target, 3, std::nullopt, round, ticks);
		if (walked.end != Progress::Going) return walked;
		if (orders.size() == given) continue;
		to = orders.back();
		begin = walked.at;
		run = 0;
		// A single step between two corners the game takes: only its end counts (docs/collision-semantics.md).
		const bool step = std::max(std::abs(to.x - begin.x), std::abs(to.y - begin.y)) <= 1;
		if (step ? scene.world.Body(static_cast<int>(to.x), static_cast<int>(to.y)) != CollisionWorld::State::Open
			: !AutoWalk::Straight(scene.world, begin, to, CollisionWorld::Layer::Movement)) ++walked.into;
	}
	return walked;
}

// session5.log, 2026-12-27: the four places where a walk stood for a second or more, with the cells it logged round the
// character. What lies beyond those is not known, and open here.
void TheFourStuckWalks() {
	// 02:29:39, the camp: a townswoman a cell off, on the way to the Blood Moor. The order was 5734,4556.
	const Position camp{5731, 4537}, moor{5746, 4599};
	Ground town{camp, {{5732, 4538, Monster}}};
	const auto toMoor = Go(town, camp, Thing(moor), Standing, Still);
	Check(toMoor.end == Progress::Arrived && toMoor.into == 0 && toMoor.ms < 9000, "round the townswoman from the first order on");
	Check(Go(town, camp, Thing(moor), WalkLeg::Round::Nobody, Still).into > 0, "fixture: a walk that knows of nobody runs into her");

	// 02:43:32, the Den of Evil: a player's stamp left behind, on the way to 7720,6680. The order was 7759,6676.
	const Position den{7762, 6673};
	Ground cave{den, {{7762, 6674, Player}, {7760, 6671, Wall}}};
	const auto on = Go(cave, den, Thing({7720, 6680}), Standing, Still);
	Check(on.end == Progress::Arrived && on.into == 0 && on.ms < 6500, "round a stamp nobody stands on");

	// 02:26:12 and 02:26:14, a passage between two walls: first one monster in it, then three.
	const Position first{7695, 5168}, second{7693, 5168}, body{7703, 5184};
	const std::vector<Cell> walls{{7696, 5166, Wall}, {7697, 5166, Wall}, {7696, 5167, Wall}, {7697, 5167, Wall}, {7697, 5168, Wall},
		{7697, 5169, Wall}, {7697, 5170, Wall}, {7691, 5168, Wall}, {7691, 5169, Wall}};
	Ground one{first, {{7694, 5169, Monster}}}, three{second, {{7694, 5169, Monster}, {7693, 5170, Monster}, {7695, 5170, Monster}}};
	for (const auto& [ground, from] : {std::pair{&one, first}, {&three, second}}) {
		ground->cells.insert(ground->cells.end(), walls.begin(), walls.end());
		const auto round = Go(*ground, from, Thing(body), Standing, Still);
		Check(round.end == Progress::Arrived && round.into == 0, "past the walls, round the lot of them");
		// Nothing but that passage: the walk goes up to them, and its stall tells.
		ground->Line(7600, 5169, 7691, 5169);
		ground->Line(7697, 5169, 7790, 5169);
		const auto up = Go(*ground, from, Thing(body), Standing, Still);
		Check(up.end == Progress::Blocked && !orders.empty() && up.ms <= 3000, "with no way past, up to them, as ever");
	}
	const auto after = Go(three, second, Thing(body), Standing, [&](uint64_t ms) {
		if (ms == 800) std::erase_if(three.cells, [](const Cell& cell) { return cell.flags != Wall; });
	});
	Check(after.end == Progress::Arrived, "and on as soon as they are gone");
}

void WhoIsGoneRound() {
	const Position from{5000, 5000}, at{5030, 5000};
	const auto thing = Thing(at);
	Ground nobody{from, {}}, pet{from, {{5010, 5000, Pet}}};
	const double plain = Go(nobody, from, thing, Standing, Still).steps;
	Check(Go(pet, from, thing, Standing, Still).steps == plain, "a pet stands in nobody's way");
	Ground monster{from, {{5010, 5000, Monster}}}, friendly{from, {{5010, 5000, Player}}};
	Check(Go(monster, from, thing, Standing, Still).into == 0 && Go(friendly, from, thing, Standing, Still).into == 0, "a monster is gone round, and a party member");
	Check(Go(monster, from, thing, WalkLeg::Round::Monsters, Still).into == 0 && Go(friendly, from, thing, WalkLeg::Round::Monsters, Still).into > 0,
		"a fight goes round monsters alone");
	// One on its way across: where it was is no place to go round.
	Ground moving{from, {{5015, 4990, Monster}}};
	const auto past = Go(moving, from, thing, Standing, [&](uint64_t ms) { moving.cells[0].y = 4990 + static_cast<int>(ms / 300); });
	Check(past.end == Progress::Arrived && past.steps - plain < 0.5, "one that walks is none to plan round");
	Ground late{from, {{5012, 4994, Monster}}};
	const auto turned = Go(late, from, thing, Standing, [&](uint64_t ms) { late.cells[0].y = 4994 + std::min(6, static_cast<int>(ms / 50)); });
	Check(turned.end == Progress::Arrived && turned.ms < 5000, "one that comes to stand on the way is gone round before the walk is stuck");
}

void TheOneWalkedTo() {
	const Position from{5000, 5000}, at{5020, 5000};
	for (const uint16_t stamp : {Monster, Player}) {
		auto target = Thing(at);
		target.unit = stamp == Monster ? 1 : 0;
		Ground ground{from, {{5020, 5000, stamp}}};
		Check(Go(ground, from, target, Standing, Still).end == Progress::Arrived, "who is walked to is no obstacle");
		// In a dead end, which it fills.
		ground.Line(5018, 4998, 5024, 4998);
		ground.Line(5018, 5002, 5024, 5002);
		ground.Line(5024, 4998, 5024, 5002);
		Check(Go(ground, from, target, Standing, Still).end == Progress::Arrived, "nor in a corner");
	}
	auto target = Thing(at);
	target.unit = 1;
	Ground crowd{from, {{5020, 5000, Monster}, {5018, 5000, Monster}, {5018, 5002, Player}, {5018, 4998, Pet}, {5020, 5002, Monster}, {5020, 4998, Player}}};
	Check(Go(crowd, from, target, WalkLeg::Round::Monsters, Still).end == Progress::Arrived, "an enemy among others, pets and party too, is got to");
	Ground item{from, {{5020, 5000, Monster}}};
	const auto beside = Go(item, from, Thing(at), Standing, Still);
	Check(beside.end == Progress::Arrived && beside.into == 0, "what somebody stands on is reached from beside them");
}

// Somebody in a doorway, with another one `second` cells along the wall.
void InADoorway() {
	const Position from{5000, 5000}, at{5030, 5000};
	const auto wall = [&](int second) {
		Ground ground{from, {{5015, 5000, Monster}}};
		ground.Line(5015, 4900, 5015, 4998);
		ground.Line(5015, 5002, 5015, std::min(5100, 5000 + second - 2));
		if (second < 90) ground.Line(5015, 5000 + second + 2, 5015, 5100);
		return ground;
	};
	auto near = wall(15), far = wall(70), none = wall(200), restless = wall(15);
	const auto other = Go(near, from, Thing(at), Standing, Still);
	Check(other.end == Progress::Arrived && other.into == 0, "with somebody in the doorway, by the next one");
	for (auto* ground : {&far, &none}) {
		const auto up = Go(*ground, from, Thing(at), Standing, Still);
		Check(up.end == Progress::Blocked && up.at.x >= 5012 && up.at.y == 5000, "with that far off, or none, up to them, and the stall tells");
	}
	const auto once = Go(restless, from, Thing(at), Standing, [&](uint64_t ms) { restless.cells[0].x = 5014 + static_cast<int>(ms / 700 % 2); });
	Check(once.end == Progress::Arrived && once.steps < other.steps + 3, "one who shifts about there does not turn the walk back and forth");
}
}

int main() {
	OrdersDroppedMidBlow();
	ArrivedMidBlow();
	StuckAtOneSpot();
	BetweenLooks();
	Chased();
	WhoIsSpared();
	TheFourStuckWalks();
	WhoIsGoneRound();
	TheOneWalkedTo();
	InADoorway();
	Passed();
	return 0;
}
