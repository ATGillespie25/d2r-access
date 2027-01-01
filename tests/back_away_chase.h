#pragma once

#include "auto_walk.h"
#include "away_course.h"
#include "route_finder.h"
#include "combat_target.h"
#include "entity_model.h"
#include "spoken_direction.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

// Maps, beasts and a held S played look by look, for the tests of where S goes.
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
	std::function<bool(Position)> known{};

	// A beast shuts the cell it stands on to the body, as the game has it: stamped while the player looks and
	// moves. Off, beasts are walked through.
	bool solid = false;
	std::vector<std::pair<size_t, uint16_t>> stamped;
	void Stamp() {
		if (!solid) return;
		auto& room = world.rooms.front();
		for (const auto& beast : beasts) {
			const auto index = static_cast<size_t>(std::lround(beast.foe.at.y)) * room.width + static_cast<size_t>(std::lround(beast.foe.at.x));
			stamped.push_back({index, room.cells[index]});
			room.cells[index] |= 0x1100;
		}
	}
	void Unstamp() {
		for (auto was = stamped.rbegin(); was != stamped.rend(); ++was) world.rooms.front().cells[was->first] = was->second;
		stamped.clear();
	}
	std::vector<uint32_t> through; // the enemies named to cut through, in turn
	std::vector<uint32_t> chosen;  // and those chosen, told or not
	uint32_t instead = 0;          // the last that took the place of another of its name
	bool onEnemy = false;          // a way led through the cell a solid beast stands on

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
		const auto turn = course.Look({world, grid, nullptr, known}, watch.Foes(), watch.Beyond(), now, running);
		const auto& found = *course.Last();
		if (found.out == Out::Cut && (chosen.empty() || chosen.back() != found.through)) chosen.push_back(found.through);
		if (turn.instead) instead = turn.through;
		if (turn.say == Course::Say::Shut) { ++cornered; said.push_back("Blocked"); }
		if (turn.say == Course::Say::Cut) {
			++cornered;
			through.push_back(turn.through);
			said.push_back((turn.around ? "Surrounded, " : "Blocked, ") + std::to_string(turn.through));
		}
		if (turn.say == Course::Say::Direction) { ++directions; said.push_back(SpokenDirection::Of(turn.way->heading, English)); }
		if (!turn.way) { Halt(); return; }
		if (solid)
			for (const auto cell : turn.way->leg)
				for (const auto& beast : beasts)
					onEnemy = onEnemy || (std::lround(beast.foe.at.x) == cell.x && std::lround(beast.foe.at.y) == cell.y);
		if (heading.x * turn.way->heading.x + heading.y * turn.way->heading.y < -0.5) ++reversals;
		heading = turn.way->heading;
		if (found.out == Out::Open) for (const auto cell : turn.way->leg)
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
		if (running) ++stops;
		if (moving || running) sent.push_back({now + lag, std::nullopt});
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
		Stamp();
		if (Struck()) { sent.clear(); order.reset(); left = 0; }
		while (!sent.empty() && sent.front().first <= now) {
			order = sent.front().second;
			if (!order) left = 0; // stopped: nothing of a step is owed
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
		Unstamp();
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
			if (way <= 0) continue;
			const Position next{beast.foe.at.x + (to.x - beast.foe.at.x) * step / way, beast.foe.at.y + (to.y - beast.foe.at.y) * step / way};
			// In the game monsters don't stand in one another: one that shuts its cell waits behind the one in front.
			if (solid && std::ranges::any_of(beasts, [&](const Beast& other) {
				return &other != &beast && Distance(other.foe.at, next) < 2 && Distance(other.foe.at, next) < Distance(other.foe.at, beast.foe.at); })) continue;
			beast.foe.at = next;
		}
	}
	Chase& Run(double seconds) {
		for (int tick = 0; tick < static_cast<int>(seconds * 20); ++tick, now += 50) {
			const bool blow = Struck(), freed = std::exchange(wasStruck, blow) && !blow;
			if (blow) { walker.Lose(now); lastOrderMs = 0; }
			if (now >= nextLook || freed) { nextLook = now + 200; if (each) each(*this); Stamp(); Look(); Unstamp(); }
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
}
