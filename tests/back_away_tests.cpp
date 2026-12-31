#include "auto_walk.h"
#include "back_away.h"
#include "route_finder.h"
#include "combat_target.h"
#include "entity_model.h"
#include "spoken_direction.h"
#include "test_support.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::BackAway;
using CollisionWorld::Layer;
using CollisionWorld::Position;
using CollisionWorld::World;

namespace {
const Strings::Table& English = Strings::For(Strings::Language::enUS);
constexpr int Size = 240;
constexpr uint16_t PlayerPath = 0x1C09; // observed native player walking mask
constexpr uint16_t Wall = 1;

double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }

World Field(Position player, uint16_t cells = 0) {
	World world;
	world.session = world.level = 1;
	world.player = player;
	world.walkingMask = PlayerPath;
	world.bodyPattern = 1; // the five-cell cross
	world.rooms = {{0, 0, Size, Size, std::vector<uint16_t>(static_cast<size_t>(Size) * Size, cells)}};
	return world;
}
void Fill(World& world, int x0, int y0, int x1, int y1, uint16_t flags) { // inclusive
	auto& room = world.rooms.front();
	for (int y = y0; y <= y1; ++y)
		for (int x = x0; x <= x1; ++x) room.cells[static_cast<size_t>(y) * room.width + x] = flags;
}
Navigation::Grid GridOf(const World& world) { return Navigation::Build(world, 60, Layer::Terrain, false); }
std::optional<Way> From(const World& world, const std::vector<Foe>& foes, const std::vector<Foe>& beyond = {}, const Way* last = nullptr) {
	const auto grid = GridOf(world);
	return Choose({world, grid}, foes, beyond, last);
}

struct Beast { Foe foe; double speed = 6; bool immobile = false; }; // subtiles a second

// A held key, as the service plays it: a look every 200 ms, orders by the walker, a character that runs
// to its last order and stops there. The beasts come on over the floor, round its walls.
struct Chase {
	World world;
	std::vector<Beast> beasts;
	double speed = 12; // a running character, about (14 at most was logged)
	uint64_t now = 1000, lag = 0; // lag: how long an order takes to be obeyed

	int looks = 0, orders = 0, stops = 0, reversals = 0, directions = 0, cornered = 0;
	double nearest = 1000, covered = 0;
	std::vector<std::string> said;
	bool closer = false;      // a way was given that comes nearer to a beast in plain sight
	uint64_t lastOrderMs = 0, tightest = 100000;
	std::function<void(Chase&)> each;

	Course course;
	Watch watch;
	AutoWalk::Walker walker;
	std::optional<Position> order;
	std::vector<std::pair<uint64_t, std::optional<Position>>> sent;
	Position heading{}, from{};
	double at = 0, left = 0; // cells of the line walked, and the part of the next one
	bool moving = false;

	// What the game does to orders: none is taken while the character is struck, and the one it was on is
	// lost; and some are dropped with nothing to show for it.
	std::vector<std::pair<uint64_t, uint64_t>> struck; // from, to
	std::function<bool(int)> dropped; // by the number of the order
	int blamed = 0;                   // ways given up as refused by the ground
	uint64_t still = 0, longest = 0;  // time spent standing, free to run and with a way to go
	uint64_t nextLook = 0;
	bool running = false, wasStruck = false;
	bool Struck() const { return std::ranges::any_of(struck, [&](const auto& blow) { return now >= blow.first && now < blow.second; }); }

	void Look() {
		++looks;
		const auto grid = GridOf(world);
		std::vector<Foe> seen;
		std::vector<uint32_t> alive;
		for (const auto& beast : beasts) {
			alive.push_back(beast.foe.id);
			if (!CombatTarget::OnScreen(world.player, beast.foe.at)) continue;
			const auto* cell = grid.At(static_cast<int>(std::lround(beast.foe.at.x)), static_cast<int>(std::lround(beast.foe.at.y)));
			if ((cell && cell->steps >= 0) || EntityModel::LineOfSight(world, world.player, beast.foe.at)) seen.push_back(beast.foe);
		}
		watch.Look(world.player, seen, alive, now);
		if (watch.Foes().empty()) { Halt(); return; }
		const auto turn = course.Look({world, grid}, watch.Foes(), watch.Beyond(), now);
		if (turn.say == Course::Say::Cornered) { ++cornered; said.push_back("Blocked"); }
		if (turn.say == Course::Say::Direction) { ++directions; said.push_back(SpokenDirection::Of(turn.way->heading, English)); }
		if (!turn.way) { Halt(); return; }
		if (heading.x * turn.way->heading.x + heading.y * turn.way->heading.y < -0.5) ++reversals;
		heading = turn.way->heading;
		for (const auto cell : turn.way->leg)
			for (const auto& foe : watch.Foes())
				if (Distance(cell, foe.at) < Distance(world.player, foe.at) - 1.8 && EntityModel::LineOfSight(world, cell, foe.at)) closer = true;
		AutoWalk::Settings settings;
		settings.layer = Layer::Movement;
		settings.headwayMs = 0;
		settings.againBlocks = settings.atOnce = false; // as steer_service has them
		if (Struck()) return;
		if (!walker.Active()) walker.Start();
		const auto walked = walker.Tick(world, turn.way->leg, now, settings, -1, !running);
		if (walked.event == AutoWalk::Event::Blocked) {
			++blamed;
			walker.Start();
		}
		if (walked.event == AutoWalk::Event::Order) {
			++orders;
			if (dropped && dropped(orders)) { moving = true; return; }
			if (lastOrderMs) tightest = std::min(tightest, now - lastOrderMs);
			lastOrderMs = now;
			sent.push_back({now + lag, walked.order});
			moving = true;
		}
	}
	void Halt() {
		if (moving) { ++stops; sent.push_back({now + lag, std::nullopt}); }
		moving = false;
		walker.Stop();
		heading = {};
	}
	void Advance(double seconds) {
		const Position before = world.player;
		Step(seconds);
		running = Distance(before, world.player) > 0 || left > 0;
		still = moving && !running && !Struck() ? still + static_cast<uint64_t>(seconds * 1000) : 0;
		longest = std::max(longest, still);
	}
	void Step(double seconds) {
		if (Struck()) { sent.clear(); order.reset(); left = 0; }
		while (!sent.empty() && sent.front().first <= now) {
			order = sent.front().second;
			sent.erase(sent.begin());
			from = world.player;
			at = 0;
		}
		if (order) {
			// From cell to cell of the line the walker proved, as the game has it: a position is whole cells.
			left += speed * seconds;
			while (left > 0) {
				const double sides = std::max(std::abs(order->x - from.x), std::abs(order->y - from.y));
				if (at >= sides) { left = 0; break; }
				const Position to{from.x + std::round((order->x - from.x) * (at + 1) / sides), from.y + std::round((order->y - from.y) * (at + 1) / sides)};
				const double length = Distance(world.player, to);
				if (length > left) break;
				if (world.Body(static_cast<int>(to.x), static_cast<int>(to.y), Layer::Movement) != CollisionWorld::State::Open) { left = 0; break; }
				++at;
				left -= length;
				covered += length;
				world.player = to;
			}
		}
		for (auto& beast : beasts) {
			const double away = Distance(beast.foe.at, world.player);
			nearest = std::min(nearest, away);
			if (beast.immobile || away <= 2) continue;
			World its = world;
			its.player = {std::round(beast.foe.at.x), std::round(beast.foe.at.y)};
			RouteFinder::Settings settings;
			settings.searchRadius = 60;
			Position to = world.player;
			if (!AutoWalk::Straight(world, beast.foe.at, world.player)) {
				const auto route = RouteFinder::FindRoute(its, world.player, settings);
				if (route.path.empty()) continue;
				to = route.path[std::min<size_t>(route.path.size() - 1, 2)];
			}
			const double way = Distance(beast.foe.at, to), step = std::min(way, beast.speed * seconds);
			if (way > 0) beast.foe.at = {beast.foe.at.x + (to.x - beast.foe.at.x) * step / way, beast.foe.at.y + (to.y - beast.foe.at.y) * step / way};
		}
	}
	Chase& Run(double seconds) {
		for (int tick = 0; tick < static_cast<int>(seconds * 20); ++tick, now += 50) {
			const bool blow = Struck(), freed = std::exchange(wasStruck, blow) && !blow;
			if (blow) { walker.Lose(now); lastOrderMs = 0; }
			if (now >= nextLook || freed) { nextLook = now + 200; if (each) each(*this); Look(); }
			Advance(0.05);
		}
		return *this;
	}
	std::string Tell(const char* what) const {
		std::string text = std::string(what) + ": looks " + std::to_string(looks) + ", orders " + std::to_string(orders) + ", stops " + std::to_string(stops)
			+ ", reversals " + std::to_string(reversals) + ", covered " + std::to_string(static_cast<int>(covered)) + ", nearest " + std::to_string(nearest)
			+ ", at " + std::to_string(static_cast<int>(world.player.x)) + "," + std::to_string(static_cast<int>(world.player.y))
			+ (closer ? ", CAME CLOSER" : "") + ", tightest " + std::to_string(tightest) + ", said:";
		for (const auto& phrase : said) text += " " + phrase + ";";
		return text;
	}
	void Steady(const char* what, int turns, int phrases) const {
		std::cout << Tell(what) << '\n';
		Check(!closer, std::string(what) + ": no way comes nearer to an enemy");
		Check(reversals <= turns, std::string(what) + ": it does not run to and fro");
		Check(static_cast<int>(said.size()) <= phrases, std::string(what) + ": it is not chatty");
		Check(tightest >= 250 || orders < 2, std::string(what) + ": orders are no faster than a walk's");
	}
};
Beast At(uint32_t id, double x, double y, double speed = 6, bool target = false) { return {{id, {x, y}, target}, speed}; }

void Decisions() {
	{
		const World world = Field({120, 120});
		const auto way = From(world, {{1, {110, 120}}});
		Check(way && way->heading.x > 0.9 && way->goal.x > 135, "one enemy on open ground is run from straight, and far");
		Check(!way->leg.empty() && Distance(way->leg.back(), {120, 120}) <= 20, "an order goes as far as an order may");
		const auto up = From(world, {{1, {120, 130}}});
		Check(up && std::string(SpokenDirection::Of(up->heading, English)) == "up", "world Y falling is up");
		Check(!From(world, {}), "from nothing there is nowhere to go");
	}
	{
		// The one targeted is fled first, its minions as well as that lets them.
		const World world = Field({120, 120});
		const std::vector<Foe> pack{{1, {126, 112}, true}, {2, {110, 118}}, {3, {109, 120}}, {4, {110, 122}}, {5, {108, 121}}};
		auto plain = pack;
		plain[0].target = false;
		const auto boss = From(world, pack), alike = From(world, plain);
		Check(boss && alike && Distance(boss->goal, pack[0].at) > Distance(alike->goal, pack[0].at) + 1, "a boss targeted is got farther away from than one that is not");
	}
	{
		// Behind a wall with no way round, seen by nobody: the walk past it is no nearing.
		World world = Field({120, 120}, Wall);
		Fill(world, 100, 117, 200, 123, 0);
		Fill(world, 100, 117, 106, 140, 0);
		Fill(world, 100, 134, 200, 140, 0);
		// In the lower corridor the way on foot is long, though the straight line is short.
		const auto way = From(world, {{1, {112, 120}}});
		Check(way && way->heading.x > 0.9, "a corridor is run along, away");
		World under = world;
		under.player = {116, 137};
		const auto turned = From(under, {{1, {130, 120}}});
		Check(turned && turned->heading.x > 0.9, "a way that passes under an enemy behind a wall comes no nearer to it, which is farther off on foot");
	}
	{
		const World world = Field({120, 120});
		std::vector<Foe> ring;
		for (int i = 0; i < 12; ++i) ring.push_back({static_cast<uint32_t>(i + 1), {120 + 8 * std::cos(i * 0.5236), 120 + 8 * std::sin(i * 0.5236)}});
		Check(!From(world, ring), "inside a ring there is nowhere to go");
		const auto out = Clear(world.player, ring);
		Check(std::hypot(out.x, out.y) > 0.99, "though a hop over it has a direction");
		// A gap as wide as half the ring.
		std::erase_if(ring, [](const Foe& foe) { return foe.at.x > 120.5; });
		const auto way = From(world, ring);
		Check(way && way->heading.x > 0.9, "a ring with a gap is left by the gap");
	}
	{
		World world = Field({120, 120}, Wall);
		Fill(world, 118, 118, 122, 122, 0);
		Check(!From(world, {{1, {118, 120}}}), "with no ground to go to there is nowhere to go");
		World unread = Field({120, 120}, CollisionWorld::Collision::Blank);
		Fill(unread, 100, 100, 122, 140, 0);
		const auto way = From(unread, {{1, {110, 120}}});
		Check(!way || way->goal.x <= 121, "ground that was not read is not gone to");
	}
	{
		// Another area begins at x 126.
		const World world = Field({120, 120});
		const auto grid = GridOf(world);
		const std::vector<NativeRooms::Room> rooms{{0, 0, 25, 48}}; // to x 125
		const auto way = Choose({world, grid, &rooms}, {{1, {110, 120}}});
		Check(way && way->goal.x < 125 && std::ranges::all_of(way->leg, [](Position cell) { return cell.x < 125; }), "the way does not leave the area");
	}
	{
		// A pocket straight away from the enemy, 8 deep, with open ground on both sides of it.
		World world = Field({120, 120});
		Fill(world, 128, 60, 200, 180, Wall);
		Fill(world, 128, 116, 146, 124, 0);
		const auto way = From(world, {{1, {110, 120}}});
		Check(way && way->goal.x < 129, "a dead end is passed by when open ground exists");
		Fill(world, 60, 60, 127, 115, Wall);
		Fill(world, 60, 125, 127, 180, Wall);
		const auto only = From(world, {{1, {110, 120}}});
		Check(only && only->goal.x > 135, "and is better than standing still");
	}
	{
		const World world = Field({120, 120});
		const auto past = From(world, {{1, {112, 120}}}, {{2, {146, 120}}, {3, {146, 118}}, {4, {146, 122}}});
		Check(past && std::abs(past->heading.y) > 0.3, "others farther off are not run into");
	}
}

void WhoCounts() {
	Watch watch;
	const Position player{100, 100};
	watch.Look(player, {{1, {110, 100}}, {2, {125, 100}}}, {1, 2}, 1000);
	Check(watch.Foes().size() == 1 && watch.Foes()[0].id == 1 && watch.Beyond().size() == 1, "those within 20 count, the others are kept in mind");
	watch.Look({96, 100}, {{1, {119, 100}}, {2, {125, 100}}}, {1, 2}, 1200);
	Check(watch.Foes().size() == 1, "one that counted goes on counting a little beyond");
	watch.Look({94, 100}, {{1, {119, 100}}, {2, {125, 100}}}, {1, 2}, 1400);
	Check(watch.Foes().size() == 2 && watch.Beyond().empty(), "with none near, all on screen count");
	watch.Look(player, {}, {1}, 1600);
	Check(watch.Foes().size() == 1 && watch.Foes()[0].id == 1, "out of sight it is still behind the player, and one that died is not");
	watch.Look(player, {}, {1}, 4300);
	Check(watch.Foes().size() == 1, "for three seconds");
	watch.Look(player, {}, {1}, 4500);
	Check(watch.Foes().empty(), "and no longer");
}

void Chases() {
	{
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 112, 120)}};
		chase.Run(6).Steady("one enemy", 0, 1);
		Check(chase.stops <= 1 && chase.covered > 30 && chase.nearest >= 7, "one enemy is outrun");
	}
	{
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 110, 120), At(2, 130, 120)}};
		chase.Run(5).Steady("two alike on opposite sides", 0, 2);
		Check(chase.stops <= 1 && chase.covered > 30, "it leaves between them, and picks one side");
	}
	{
		// They take turns to be the nearer one.
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 108, 116, 0), At(2, 108, 124, 0)}};
		chase.each = [](Chase& run) {
			const double sway = run.looks % 2 ? 2 : -2;
			run.beasts[0].foe.at = {run.world.player.x - 10 + sway, run.world.player.y - 4};
			run.beasts[1].foe.at = {run.world.player.x - 10 - sway, run.world.player.y + 4};
		};
		chase.Run(6).Steady("two that shift", 0, 1);
		Check(chase.stops == 0 && chase.covered > 60, "it does not stop and start as they shift");
	}
	{
		Chase chase{.world = Field({120, 120}), .beasts = {}};
		for (int i = 0; i < 12; ++i) chase.beasts.push_back(At(i + 1, 120 + 9 * std::cos(i * 0.5236), 120 + 9 * std::sin(i * 0.5236), 3));
		chase.Run(5).Steady("a ring", 2, 3);
		Check(chase.cornered == 1, "a ring is told once, however long the key is held");
	}
	{
		// A corridor from x 60 to 160 with its end shut, and a side way at 140 to open ground.
		World world = Field({110, 120}, Wall);
		Fill(world, 60, 117, 160, 123, 0);
		Chase dead{.world = world, .beasts = {At(1, 100, 120)}};
		dead.Run(8).Steady("a corridor with a dead end", 1, 3);
		Check(dead.cornered == 1 && dead.world.player.x > 150, "a dead end with no other way is run to its end, and told once");
		Fill(world, 134, 60, 140, 117, 0);
		Chase side{.world = world, .beasts = {At(1, 100, 120)}};
		side.Run(6).Steady("a corridor with a side way", 0, 3);
		Check(side.cornered == 0 && side.world.player.y < 110, "the side way is taken, not the dead end");
	}
	{
		// A corridor that turns back beside itself, the enemy behind.
		World world = Field({110, 120}, Wall);
		Fill(world, 60, 117, 140, 123, 0);
		Fill(world, 134, 117, 140, 140, 0);
		Fill(world, 60, 134, 140, 140, 0);
		Chase chase{.world = world, .beasts = {At(1, 98, 120)}};
		chase.Run(7).Steady("a corridor that turns back", 1, 5);
		Check(chase.world.player.y > 130 && chase.nearest > 8, "it is followed round its bend");
	}
	{
		// A closed room, all in view: it runs round in it rather than into a corner to stay.
		World world = Field({120, 120}, Wall);
		Fill(world, 105, 105, 135, 135, 0);
		Chase chase{.world = world, .beasts = {At(1, 112, 120, 5)}};
		chase.Run(10).Steady("a closed room", 6, 14);
		Check(chase.nearest > 1.9 && chase.covered > 40, "in a closed room it keeps going");
	}
	{
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 120, 111, 7, true), At(2, 111, 116, 4), At(3, 110, 120, 4), At(4, 112, 118, 4)}};
		chase.Run(5).Steady("a boss with minions", 0, 3);
		Check(Distance(chase.world.player, chase.beasts[0].foe.at) > 20, "the boss is outrun");
	}
	{
		// A pack coming on at speeds of their own, each a little off the straight line.
		Chase chase{.world = Field({120, 120}), .beasts = {}};
		for (int i = 0; i < 8; ++i) chase.beasts.push_back(At(i + 1, 106 - i % 3 * 3, 110 + i * 3, 5 + i % 4));
		chase.each = [](Chase& run) {
			for (auto& beast : run.beasts) beast.foe.at.y += (run.looks + beast.foe.id) % 3 ? 0.7 : -1.4; };
		chase.Run(6).Steady("a pack", 0, 3);
		Check(chase.stops <= 1 && chase.covered > 40, "a pack is outrun without a pause");
	}
	{
		// A guest's orders are obeyed late.
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 110, 116), At(2, 111, 123, 7), At(3, 108, 119, 8)}, .lag = 350};
		chase.Run(6).Steady("a slow connection", 0, 2);
		Check(chase.stops == 0 && chase.covered > 55, "a slow connection makes it no less steady");
	}
	{
		// One that is quicker than the player.
		Chase chase{.world = Field({120, 120}), .beasts = {At(1, 108, 120, 14)}};
		chase.Run(5).Steady("a quicker one", 0, 3);
	}
	{
		// Pillars in the way.
		World world = Field({100, 120});
		for (int x = 110; x < 230; x += 14) for (int y = 20; y < 220; y += 14) Fill(world, x, y + x % 5, x + 4, y + 4 + x % 5, Wall);
		Chase chase{.world = world, .beasts = {At(1, 90, 118), At(2, 91, 124, 7)}};
		chase.Run(7).Steady("pillars", 0, 7);
		Check(chase.stops <= 1 && chase.covered > 60, "pillars are run between");
	}
	{
		World world = Field({120, 120}, Wall);
		Fill(world, 118, 118, 122, 122, 0);
		Chase chase{.world = world, .beasts = {At(1, 119, 119, 0)}};
		chase.Run(5).Steady("no ground", 0, 1);
		Check(chase.cornered == 1 && chase.orders == 0, "with no ground it says so once and gives no order");
	}
}

// The game drops orders: S must neither stand waiting for one nor shut good ground for it.
void Dropped() {
	const auto blows = [](uint64_t from, uint64_t to, uint64_t every, uint64_t lasts) {
		std::vector<std::pair<uint64_t, uint64_t>> struck;
		for (uint64_t at = from; at < to; at += every) struck.push_back({at, at + lasts});
		return struck;
	};
	const auto open = [] { return Chase{.world = Field({120, 120}), .beasts = {At(1, 112, 120)}}; };
	const auto check = [](const Chase& chase, const std::string& name, uint64_t standing, double covered) {
		std::cout << name << ": stood " << chase.longest << " ms at most, blamed " << chase.blamed << ", covered " << chase.covered << '\n';
		Check(chase.blamed == 0, name + ": no ground is blamed");
		Check(chase.longest <= standing, name + ": it is soon under way again");
		Check(chase.covered >= covered, name + ": it gets away");
	};
	{
		Chase chase = open();
		chase.dropped = [](int order) { return order % 2 == 1; };
		check(chase.Run(6), "every other order dropped", 450, 30);
	}
	{
		Chase chase = open();
		chase.struck = blows(1300, 7000, 700, 300);
		check(chase.Run(6), "struck again and again", 50, 25);
	}
	{
		Chase chase = open();
		chase.struck = blows(1000, 7000, 500, 400);
		check(chase.Run(6), "hardly a moment free", 50, 8);
	}
	{
		Chase chase = open();
		chase.struck = {{1000, 6000}};
		check(chase.Run(7), "held for five seconds", 50, 10);
		Check(chase.said.size() == 1, "the way is said at once, not when the character is free");
	}
	{
		// A blow so short that no look falls into it.
		Chase chase = open();
		chase.struck = {{2050, 2100}};
		check(chase.Run(4), "a short blow between two looks", 50, 25);
	}
	{
		Chase chase = open();
		chase.dropped = [](int) { return true; };
		chase.Run(6);
		Check(chase.blamed > 0, "ground the game will not walk is still found out");
	}
}

// Many maps and packs drawn by chance: what must hold whatever the ground.
void Anywhere() {
	uint32_t seed = 12345;
	const auto draw = [&seed](int below) { seed = seed * 1664525 + 1013904223; return static_cast<int>((seed >> 8) % static_cast<uint32_t>(below)); };
	int stops = 0, phrases = 0, reversals = 0, still = 0;
	constexpr int Runs = 60;
	for (int run = 0; run < Runs; ++run) {
		World world = Field({120, 120});
		for (int block = 0; block < run % 4 * 25; ++block) {
			const int x = draw(200) + 10, y = draw(200) + 10, width = 2 + draw(14), height = 2 + draw(14);
			if (x - 3 <= 120 && x + width + 3 >= 120 && y - 3 <= 120 && y + height + 3 >= 120) continue;
			Fill(world, x, y, x + width, y + height, Wall);
		}
		Chase chase{.world = world, .beasts = {}, .lag = run % 5 == 0 ? 250u : 0u};
		const int count = 1 + draw(7);
		const bool standing = run % 3 == 0;
		for (int i = 0; i < count; ++i) {
			const double turn = draw(628) / 100.0 * (run % 2 ? 0.4 : 1), away = 5 + draw(18);
			chase.beasts.push_back(At(i + 1, std::round(120 + away * std::cos(turn)), std::round(120 + away * std::sin(turn)), standing ? 0 : 3 + draw(8), i == 0 && draw(2)));
		}
		// However many turns it takes, it must not wear its way toward one that stands still.
		std::vector<double> counted(chase.beasts.size(), 0);
		double worn = 0;
		if (standing) chase.each = [&](Chase& at) {
			for (const auto& foe : at.watch.Foes()) {
				const double away = Distance(at.world.player, foe.at);
				auto& first = counted[foe.id - 1];
				if (!first) first = away;
				if (EntityModel::LineOfSight(at.world, at.world.player, foe.at)) worn = std::max(worn, first - away);
			}
		};
		chase.Run(4);
		const std::string name = "map " + std::to_string(run);
		if (worn > 3 || chase.closer || chase.reversals > 1 || chase.stops > 2) std::cout << "worn " << worn << ' ' << chase.Tell(name.c_str()) << '\n';
		Check(!chase.closer, name + ": no way comes nearer to an enemy");
		Check(worn <= 3, name + ": nor do many ways one after another");
		Check(chase.tightest >= 250 || chase.orders < 2, name + ": orders are no faster than a walk's");
		stops += chase.stops; phrases += static_cast<int>(chase.said.size()); reversals += chase.reversals; still += chase.covered < 1;
	}
	std::cout << Runs << " maps of 4 seconds: " << stops << " stops, " << reversals << " reversals, " << phrases << " phrases, " << still << " cornered from the start\n";
	Check(stops <= Runs / 2 && reversals <= Runs / 10 && phrases <= Runs * 3, "it is steady on the whole");
}

void Quick() {
	// The worst of it: the screen all floor, with as many enemies as are weighed.
	const World world = Field({120, 120});
	const auto grid = GridOf(world);
	std::vector<Foe> foes;
	for (int i = 0; i < 30; ++i) foes.push_back({static_cast<uint32_t>(i + 1), {105.0 - i % 5, 105.0 + i}});
	const auto start = std::chrono::steady_clock::now();
	for (int i = 0; i < 20; ++i) (void)Choose({world, grid}, foes);
	std::cout << "a look: " << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 20 << " ms\n";
}
}

int main() {
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
	Decisions();
	WhoCounts();
	Chases();
	Dropped();
	Anywhere();
	Quick();
	Passed();
}
