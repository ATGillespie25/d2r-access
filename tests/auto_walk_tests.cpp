#include "auto_walk.h"
#include "route_finder.h"
#include "retreat_collision.h"
#include "test_support.h"

#include <cmath>
#include <vector>

using namespace D2RAccess;
using AutoWalk::Event;
using CollisionWorld::Position;
using CollisionWorld::World;

namespace {
constexpr int Size = 120;
constexpr uint16_t PlayerPath = 0x1C09; // observed native player walking mask
constexpr uint16_t Wall = 1;

World Field(Position player, int pattern = 0) {
	World world;
	world.session = world.level = 1;
	world.player = player;
	world.bodyPattern = pattern;
	world.walkingMask = PlayerPath;
	world.rooms = {{0, 0, Size, Size, std::vector<uint16_t>(static_cast<size_t>(Size) * Size, 0)}};
	return world;
}
void Fill(World& world, int x0, int y0, int x1, int y1, uint16_t flags) { // inclusive
	auto& room = world.rooms.front();
	for (int y = y0; y <= y1; ++y)
		for (int x = x0; x <= x1; ++x) room.cells[static_cast<size_t>(y) * room.width + x] = flags;
}
double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
}

int main() {
	const AutoWalk::Settings settings;
	const RouteFinder::Settings routing;
    {
        // A monster arrives on an order already under way: change direction
        // at the order interval instead of waiting for the stall timeout.
        World world = Field({20, 60}, 1);
        RouteFinder::Settings retreatRoute;
        retreatRoute.layer = CollisionWorld::Layer::Movement;
        AutoWalk::Settings retreatWalk;
        retreatWalk.layer = CollisionWorld::Layer::Movement;
        AutoWalk::Walker walker;
        walker.Start();
        const Position target{80, 60};
        const auto first = walker.Tick(world, RouteFinder::FindRoute(world, target, retreatRoute).path, 1000, retreatWalk);
        Check(first.event == Event::Order, "retreat gives its first order immediately");
        Fill(world, 25, 60, 25, 60, 0x1100);
        Check(AutoWalk::Straight(world, world.player, first.order), "ordinary terrain routes ignore a transient monster");
        Check(!AutoWalk::Straight(world, world.player, first.order, CollisionWorld::Layer::Movement), "retreat sees the monster blocking its order");
        const auto route = RouteFinder::FindRoute(world, target, retreatRoute);
        Check(route.reachable, "retreat finds a detour around the monster");
        const auto changed = walker.Tick(world, route.path, 1300, retreatWalk);
        Check(changed.event == Event::Order && changed.order.y != first.order.y, "retreat changes the blocked order before the stall timeout");
        Check(AutoWalk::Straight(world, world.player, changed.order, CollisionWorld::Layer::Movement), "new retreat order fits beside the monster");
    }
    {
        World world = Field({20, 60}, 1);
        Fill(world, 18, 58, 22, 62, 0x1100);
        RouteFinder::Settings retreat;
        retreat.layer = CollisionWorld::Layer::Movement;
        const auto route = RouteFinder::FindRoute(world, {80, 60}, retreat);
        Check(!route.known && route.path.empty(), "a completely surrounded player is not promised an escape through monsters");
    }
    {
        World world;
        world.player = {22675.06561, 14313.21709};
        world.bodyPattern = 1;
        world.walkingMask = PlayerPath;
        CollisionWorld::RoomGrid room{22647, 14285, 57, 57, {}};
        for (const auto [flags, count] : RetreatCollision) room.cells.insert(room.cells.end(), count, flags);
        world.rooms.push_back(std::move(room));
        const Position entrance{22722, 14430};
        const auto terrain = RouteFinder::FindRoute(world, entrance, routing);
        RouteFinder::Settings retreatRoute;
        retreatRoute.layer = CollisionWorld::Layer::Movement;
        AutoWalk::Settings retreatWalk;
        retreatWalk.layer = CollisionWorld::Layer::Movement;
        const auto retreat = RouteFinder::FindRoute(world, entrance, retreatRoute);
        Check(terrain.known && retreat.known, "captured death encounter has a locally usable retreat route");
        for (const auto point : retreat.path)
            Check(world.Body(static_cast<int>(point.x), static_cast<int>(point.y), CollisionWorld::Layer::Movement) == CollisionWorld::State::Open,
                "captured retreat detour never walks through a monster or wall");
        const auto leg = AutoWalk::Leg(world, retreat.path, retreatWalk);
        Check(AutoWalk::Straight(world, world.player, leg, CollisionWorld::Layer::Movement), "captured retreat order follows the live open ground");
        Check(Distance(world.player, retreat.path.back()) > 10, "captured retreat gets beyond the immediate pack");
    }

	{
		const World world = Field({20, 20});
		Check(AutoWalk::Straight(world, {20, 20}, {40, 33}), "open floor is walked straight");
		World walled = Field({20, 20});
		Fill(walled, 30, 0, 30, Size - 1, Wall);
		Check(!AutoWalk::Straight(walled, {20, 20}, {40, 20}), "a wall across the line stops a straight walk");
		// Two walls meeting at a corner leave no way between them.
		World corner = Field({20, 20});
		Fill(corner, 21, 20, 21, 20, Wall);
		Fill(corner, 20, 21, 20, 21, Wall);
		Check(!AutoWalk::Straight(corner, {20, 20}, {21, 21}), "a diagonal between two wall corners is not a way through");
	}
	{
		// A long straight route: the order is as far as the reach allows, no farther.
		const World world = Field({20, 60});
		const auto route = RouteFinder::FindRoute(world, {100, 60}, routing);
		Check(route.reachable, "fixture: the far side is reachable");
		const auto leg = AutoWalk::Leg(world, route.path, settings);
		Check(Distance(world.player, leg) <= settings.reach, "an order is never given past the reach");
		Check(Distance(world.player, leg) >= settings.reach - 2, "on open floor the order is as far as the reach allows");
	}
	{
		// Round a wall: the order stops at the corner, where the straight walk ends.
		World world = Field({50, 60});
		Fill(world, 60, 40, 60, 80, Wall);
		const auto route = RouteFinder::FindRoute(world, {70, 60}, routing);
		Check(route.reachable, "fixture: the far side of the wall is reachable");
		const auto leg = AutoWalk::Leg(world, route.path, settings);
		Check(AutoWalk::Straight(world, world.player, leg), "the order is a point the body walks straight to");
		Check(leg.x < 60, "the order does not lie beyond the wall");
	}
	{
		// The walker: one order, silence while it is walked, the next as it is neared.
		World world = Field({20, 60});
		const Position target{100, 60};
		AutoWalk::Walker walker;
		Check(walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 0, settings).event == Event::None,
			"a walker not started gives no order");
		walker.Start();
		const auto first = walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 1000, settings);
		Check(first.event == Event::Order, "a started walker gives its first order at once");
		world.player = {25, 60};
		Check(walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 1300, settings).event == Event::None,
			"no new order while the last one is still far ahead");
		world.player = {first.order.x - 3, 60};
		const auto second = walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 1600, settings);
		Check(second.event == Event::Order, "the next order is given as the last one is neared");
		Check(second.order.x > first.order.x, "the next order lies farther along the route");
		world.player = {second.order.x - 3, 60};
		const auto last = walker.Tick(world, {second.order}, 2000, settings);
		Check(last.event == Event::None, "near the cell it is on its way to it is not sent there again");
		Check(walker.Tick(world, {second.order}, 2100, settings, -1, true).event == Event::Order, "unless it stands");
		walker.Stop();
		Check(!walker.Active(), "a stopped walker is not active");
	}
	{
		// Standing still: the order is given again, then the walk is blocked.
		const World world = Field({20, 60});
		const auto path = RouteFinder::FindRoute(world, {100, 60}, routing).path;
		AutoWalk::Walker walker;
		walker.Start();
		uint64_t now = 1000;
		Check(walker.Tick(world, path, now, settings).event == Event::Order, "fixture: first order");
		int orders = 0;
		Event last = Event::None;
		for (int i = 0; i < 100 && last != Event::Blocked; ++i) {
			now += 100;
			last = walker.Tick(world, path, now, settings).event;
			if (last == Event::Order) ++orders;
		}
		Check(last == Event::Blocked, "a walk that covers no ground ends blocked");
		Check(orders == settings.stallOrders - 1, "the order is given again before the walk gives up");
		Check(now - 1000 >= settings.stallMs * settings.stallOrders, "giving up takes the full patience");
		Check(now - 1000 <= 2200, "which is about two seconds: the player hears by then that it goes nowhere");
	}
	{
		// Orders dropped: the character is seen to stand, or known to be unable to act.
		const World world = Field({20, 60});
		const auto path = RouteFinder::FindRoute(world, {100, 60}, routing).path;
		AutoWalk::Walker walker;
		walker.Start();
		Check(walker.Tick(world, path, 1000, settings, -1, true).event == Event::Order, "fixture: first order");
		Check(walker.Tick(world, path, 1250, settings, -1, true).event == Event::None && walker.OrderFrom(settings) == 1400,
			"one that has not set out yet may have its order still on the way");
		Check(walker.Tick(world, path, 1400, settings, -1, true).event == Event::Order, "for so long, and no longer");
		World gone = world;
		gone.player.x += 3;
		Check(walker.Tick(gone, path, 1410, settings, -1, true).event == Event::Order, "once it went and is seen to stand, at once");
		Check(walker.Tick(gone, path, 1420, settings, -1, true).event == Event::None && walker.OrderFrom(settings) == 1810,
			"pinned there, it has not set out again, and no order goes out at every look");
		Check(walker.Tick(gone, path, 1700, settings).event == Event::None, "one not seen to stand is left to it");
		for (uint64_t now = 1700; now < 9700; now += 50) walker.Lose(now);
		const auto after = walker.Tick(world, path, 9700, settings);
		Check(after.event == Event::Order && after.stall == AutoWalk::Stall::None, "after eight seconds of blows the order is given at once, and nothing is blocked");
		Event last = Event::None;
		uint64_t now = 9700;
		while (last != Event::Blocked && now < 30000) last = walker.Tick(world, path, now += 50, settings, -1, true).event;
		Check(last == Event::Blocked, "ground that is refused to a character free to act is still blocked");
		Check(now - 9700 + 700 >= settings.stallMs * settings.stallOrders, "after the full patience, the blows left out");
	}
	{
		// Pinned: it went a little and stands for good. One order at once, then no more than to one that never set out.
		const World world = Field({20, 60});
		World pinned = world;
		pinned.player.x += 2;
		const auto path = RouteFinder::FindRoute(world, {100, 60}, routing).path;
		AutoWalk::Walker walker;
		walker.Start();
		(void)walker.Tick(world, path, 1000, settings);
		std::vector<uint64_t> orderedAt;
		Event last = Event::None;
		for (uint64_t now = 1007; now < 4000 && last != Event::Blocked; now += 7) {
			last = walker.Tick(pinned, path, now, settings, -1, true).event;
			if (last == Event::Order) orderedAt.push_back(now);
		}
		// About 290 updates: one order at once, then every `unstartedMs`, and the stall's own.
		Check(!orderedAt.empty() && orderedAt.front() == 1007, "one at once");
		Check(orderedAt.size() <= 7, "and not one at every update");
		Check(last == Event::Blocked, "and it ends blocked");
	}
	{
		// SEEN 2026-12-31 in the camp: a step out, and the game takes it back. That is not having gone.
		const World world = Field({20, 60});
		World stepped = world;
		stepped.player.x += 1;
		const std::vector<Position> path{{40, 60}};
		AutoWalk::Walker walker;
		walker.Start();
		(void)walker.Tick(world, path, 1000, settings);
		int orders = 0;
		bool blocked = false;
		for (uint64_t now = 1007; now < 1240; now += 14) {
			const auto out = walker.Tick(stepped, path, now, settings).event;
			const auto back = walker.Tick(world, path, now + 7, settings, -1, true).event;
			orders += (out == Event::Order) + (back == Event::Order);
			blocked |= out == Event::Blocked || back == Event::Blocked;
		}
		Check(orders == 0 && !blocked, "back where it was, it gets no order at once, and that is no loop");
		Check(walker.Tick(world, path, 1250, settings, -1, true).event == Event::Order, "it is ordered again when orders may be");
	}
	{
		// A corner of short legs: at each it stands one update and no longer.
		for (const uint64_t step : {7, 16, 33}) {
			World world = Field({20, 60});
			AutoWalk::Walker walker;
			walker.Start();
			uint64_t now = 1000;
			(void)walker.Tick(world, {{22, 60}}, now, settings);
			for (int leg = 1; leg <= 5; ++leg) {
				now += step;
				world.player = {20.0 + 2 * leg, 60};
				const std::vector<Position> next{{22.0 + 2 * leg, 60}};
				Check(walker.Tick(world, next, now, settings, -1, true).event == Event::Order, "a short leg is followed at once");
			}
		}
	}
	{
		// Slow progress is progress: no block while ground is covered.
		World world = Field({20, 60});
		const Position target{100, 60};
		AutoWalk::Walker walker;
		walker.Start();
		bool blocked = false;
		for (int i = 0; i < 60; ++i) {
			world.player.x = 20 + i;
			const auto step = walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 1000 + i * 1000ULL, settings);
			blocked |= step.event == Event::Blocked;
		}
		Check(!blocked, "a slow walk that keeps covering ground is never blocked");
	}
	{
		// Round and round one spot: ground is covered, so only the wander check ends it.
		World world = Field({60, 60});
		const auto path = RouteFinder::FindRoute(world, {100, 60}, routing).path;
		AutoWalk::Walker walker;
		walker.Start();
		AutoWalk::Step step;
		uint64_t now = 1000;
		for (int i = 0; i < 200 && step.event != Event::Blocked; ++i, now += 200) {
			world.player = {60.0 + 1.4 * std::cos(i * 1.3), 60.0 + 1.4 * std::sin(i * 1.3)};
			step = walker.Tick(world, path, now, settings);
		}
		Check(step.event == Event::Blocked && step.stall == AutoWalk::Stall::Wander, "a walk circling one spot ends blocked");
		Check(now - 1000 >= settings.wanderMs && now - 1000 <= 2800, "only after the wander time, and that is short too");
	}
	{
		// A pendulum: well clear of one spot, the way left never shorter.
		World world = Field({60, 60});
		AutoWalk::Walker walker;
		walker.Start();
		AutoWalk::Step step;
		uint64_t now = 1000;
		for (int i = 0; i < 200 && step.event != Event::Blocked; ++i, now += 200) {
			world.player = {60, (i / 5) % 2 ? 50.0 : 70.0};
			const auto path = RouteFinder::FindRoute(world, {100, 60}, routing).path;
			step = walker.Tick(world, path, now, settings, 55 + (i % 2) * 5);
		}
		Check(step.event == Event::Blocked && step.stall == AutoWalk::Stall::Headway, "a walk that gets no nearer ends blocked");
		Check(now - 1000 >= settings.headwayMs, "only after the headway time");
	}
	{
		// An order that ends short of the same cell again, after another place: a loop of two places.
		const World world = Field({20, 60});
		const std::vector<Position> path{{40, 60}};
		World there = world, back = world;
		there.player = {23, 60};
		AutoWalk::Walker walker;
		walker.Start();
		Check(walker.Tick(world, path, 1000, settings).event == Event::Order, "fixture: first order");
		Check(walker.Tick(there, path, 1300, settings, 50, true).event == Event::Order, "it stands short, and is ordered on");
		Check(walker.Tick(back, path, 1600, settings, 50, true).event == Event::Order, "and short of it back where it was, too");
		const auto again = walker.Tick(there, path, 1900, settings, 50, true);
		Check(again.event == Event::Blocked && again.stall == AutoWalk::Stall::Again, "the second time it comes round is blocked");
		walker.Start();
		Check(walker.Tick(world, path, 2000, settings).event == Event::Order && walker.Tick(there, path, 2300, settings, 50, true).event == Event::Order,
			"a walk planned again has forgotten it");

		// The way left shorter: that is no loop.
		walker.Start();
		(void)walker.Tick(world, path, 1000, settings, 50);
		(void)walker.Tick(there, path, 1300, settings, 50, true);
		(void)walker.Tick(back, path, 1600, settings, 49, true);
		Check(walker.Tick(there, path, 1900, settings, 48, true).event == Event::Order, "the same place again, but nearer, goes on");

		// One stand, seen in five looks, is one.
		walker.Start();
		(void)walker.Tick(world, path, 1000, settings, 50);
		bool blocked = false;
		for (int i = 0; i < 5; ++i) blocked |= walker.Tick(there, path, 1300 + i * 20ULL, settings, 50, true).event == Event::Blocked;
		Check(!blocked, "the looks at one stand are not the loop coming round");

		// A blow took the order: it stood because it was hit.
		walker.Start();
		(void)walker.Tick(world, path, 1000, settings, 50);
		for (uint64_t at = 1300; at <= 1900; at += 300) {
			walker.Lose(at - 100);
			blocked |= walker.Tick(there, path, at, settings, 50, true).event == Event::Blocked;
			blocked |= walker.Tick(back, path, at + 100, settings, 50).event == Event::Blocked;
		}
		Check(!blocked, "nor is an order lost to a blow");

		// S has refusals of its own.
		AutoWalk::Settings open = settings;
		open.againBlocks = false;
		walker.Start();
		(void)walker.Tick(world, path, 1000, open, 50);
		(void)walker.Tick(there, path, 1300, open, 50, true);
		(void)walker.Tick(back, path, 1600, open, 50, true);
		Check(walker.Tick(there, path, 1900, open, 50, true).event == Event::Order, "switched off, it goes on");
	}
	{
		// A wall newly seen: the way grows, then closes in again; the count starts over.
		World world = Field({20, 60});
		const Position target{100, 60};
		AutoWalk::Walker walker;
		walker.Start();
		bool blocked = false;
		double left = 80;
		for (int i = 0; i < 100; ++i) {
			world.player.x = 20 + (i % 40);
			if (i == 30) left += settings.regrowSteps + 10;
			left -= 0.8;
			const auto step = walker.Tick(world, RouteFinder::FindRoute(world, target, routing).path, 1000 + i * 1000ULL, settings, left);
			blocked |= step.event == Event::Blocked;
		}
		Check(!blocked, "a detour that keeps closing in is never blocked");
	}
	Passed();
	return 0;
}
