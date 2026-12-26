#include "entity_radar.h"
#include "route_legs.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;
using RouteLegs::Leg;
using RouteLegs::Position;
namespace {
// World steps of the ways the arrows walk: one arrow walks a world axis, two a diagonal.
constexpr Position Up{0, -1}, UpRight{1, -1}, Right{1, 0}, DownRight{1, 1}, DownLeft{-1, 1}, Left{-1, 0}, UpLeft{-1, -1};
constexpr auto Arrows = SpokenDirection::Style::Arrows, Compass = SpokenDirection::Style::Compass, Clock = SpokenDirection::Style::Clock;
const auto& English = Strings::For(Strings::Language::enUS);

struct Walk {
	std::vector<Position> path;
	std::set<std::pair<int, int>> cells{{0, 0}};
	Position at{};
	Walk& Go(Position step, int count) {
		for (int i = 0; i < count; ++i) {
			at = {at.x + step.x, at.y + step.y};
			path.push_back(at);
			cells.insert({static_cast<int>(at.x), static_cast<int>(at.y)});
		}
		return *this;
	}
	// Only the way's own cells are floor: a corridor exactly as wide as the way.
	RouteLegs::Passable Corridor() const { return [cells = cells](int x, int y) { return cells.contains({x, y}); }; }
	// A corridor one cell wider than the way on every side.
	RouteLegs::Passable Wide() const {
		return [cells = cells](int x, int y) {
			for (int dy = -1; dy <= 1; ++dy)
				for (int dx = -1; dx <= 1; ++dx)
					if (cells.contains({x + dx, y + dy})) return true;
			return false;
		};
	}
};
RouteLegs::Passable Everywhere() { return [](int, int) { return true; }; }
std::vector<Leg> Legs(const Walk& walk, const RouteLegs::Passable& passable, std::vector<size_t> doors = {},
	SpokenDirection::Style style = SpokenDirection::Style::Arrows) {
	return RouteLegs::Describe({0, 0}, walk.path, doors, passable, style);
}
int Bucket(const Leg& leg) { return SpokenDirection::Bucket(leg.delta, Arrows); }

void Corners() {
	Walk walk;
	walk.Go(UpLeft, 20).Go(UpRight, 15);
	const auto legs = Legs(walk, walk.Corridor());
	Check(legs.size() == 2, "a corridor that turns once is two legs");
	Check(Bucket(legs[0]) == 7 && Bucket(legs[1]) == 1, "up left, then up right");
	Check(std::abs(legs[0].length - 20 * std::sqrt(2.0)) < 1e-6, "a leg's length is the straight line it covers, in units");
	Check(RouteLegs::Speak("Akara", legs, false, {}, English) == "Route to Akara, 49 units: up left, 28; then up right, 21",
		"the route says its whole length, then each leg");
	Check(RouteLegs::Speak("Akara", legs, false, {.total = false}, English) == "Route to Akara: up left, 28; then up right, 21",
		"without the whole length the route says only its legs");
	Check(RouteLegs::Speak("Akara", legs, false, {.legs = false}, English) == "Route to Akara, 49 units",
		"without its legs the route says only its whole length");
	Check(RouteLegs::Speak("Akara", legs, true, {.total = false, .legs = false}, English) == "Route to Akara. Part of it crosses ground not seen yet",
		"with neither, the route names its target and still warns of unseen ground");
}

// Whether `legs` walk from `from` one cell at a time over `passable` ground, each
// one of the eight ways, a diagonal step only with the body fitting on both
// cells beside it.
bool Walkable(Position from, const std::vector<Leg>& legs, const RouteLegs::Passable& passable) {
	int x = static_cast<int>(from.x), y = static_cast<int>(from.y);
	for (const auto& leg : legs) {
		if (leg.door) continue;
		const int dx = static_cast<int>(leg.delta.x), dy = static_cast<int>(leg.delta.y);
		if (dx && dy && std::abs(dx) != std::abs(dy)) return false;
		const int steps = std::max(std::abs(dx), std::abs(dy)), sx = (dx > 0) - (dx < 0), sy = (dy > 0) - (dy < 0);
		for (int i = 0; i < steps; ++i) {
			if (!passable(x + sx, y + sy) || (sx && sy && (!passable(x + sx, y) || !passable(x, y + sy)))) return false;
			x += sx; y += sy;
		}
	}
	return true;
}

void OpenGround() {
	// The search's own way across open floor: all its diagonal steps first, then straight on.
	Walk walk;
	walk.Go(UpLeft, 10).Go(Left, 10);
	const auto legs = Legs(walk, Everywhere());
	Check(legs.size() == 2 && Walkable({0, 0}, legs, Everywhere()), "across open floor a way is legs the stick walks");
	Check(std::abs(RouteLegs::Length(legs) - (10 * std::sqrt(2.0) + 10)) < 1e-6, "as long as the way");
	Walk zigzag;
	for (int i = 0; i < 10; ++i) zigzag.Go(UpLeft, 1).Go(Left, 1);
	const auto straight = Legs(zigzag, Everywhere());
	Check(straight.size() == 2 && Walkable({0, 0}, straight, Everywhere()), "a zigzag of the search is two legs, not twenty");
	const auto walled = Legs(walk, walk.Corridor());
	Check(walled.size() == 2, "the same cells between walls keep their corner");
	// A way some hundreds of cells long is laid out a stretch at a time.
	Walk far;
	for (int i = 0; i < 40; ++i) far.Go(UpLeft, 3).Go(Left, 2).Go(Up, 2);
	const RouteLegs::End there{static_cast<int>(far.at.x) - 3, static_cast<int>(far.at.y) - 3,
		static_cast<int>(far.at.x) + 3, static_cast<int>(far.at.y) + 3};
	const auto across = RouteLegs::Describe({0, 0}, far.path, {}, Everywhere(), Arrows, &there);
	Position end{};
	for (const auto& leg : across) end = {end.x + leg.delta.x, end.y + leg.delta.y};
	Check(across.size() <= 2 && Walkable({0, 0}, across, Everywhere()), "a long staircase over open floor is a leg or two");
	Check(end.x >= there.minX && end.x <= there.maxX && end.y >= there.minY && end.y <= there.maxY, "and comes to the end");
}

void Doors() {
	Walk walk;
	walk.Go(UpLeft, 10).Go(UpLeft, 2).Go(UpLeft, 10);
	const auto legs = Legs(walk, walk.Corridor(), {10, 11});
	Check(legs.size() == 3 && !legs[0].door && legs[1].door && !legs[2].door, "a shut door on the way is a leg of its own");
	Check(RouteLegs::Speak("Cain", legs, false, {}, English).find("up left, 14; then door; then up left, 17") != std::string::npos,
		"a door is opened from the cell before it, and its two cells are said once");
}

void Jogs() {
	// A corridor along a world axis, one cell wider than the way on each side.
	Walk walk;
	walk.Go(Up, 20).Go(Right, 1).Go(Up, 20);
	const RouteLegs::End beside{0, -41, 2, -39};
	const auto legs = RouteLegs::Describe({0, 0}, walk.path, {}, walk.Wide(), Arrows, &beside);
	Check(legs.size() == 1 && Bucket(legs[0]) == 0, "a jog the corridor leaves room to walk past is not a turn");
	const auto exact = Legs(walk, walk.Wide());
	Check(RouteLegs::Length(exact) > 40 && Walkable({0, 0}, exact, walk.Wide()), "to the way's very cell the legs still walk");
	Position end{};
	for (const auto& leg : exact) end = {end.x + leg.delta.x, end.y + leg.delta.y};
	Check(end.x == walk.at.x && end.y == walk.at.y, "and end where the way does");
	Walk first;
	first.Go(Right, 1).Go(Up, 20);
	const RouteLegs::End ahead{0, -21, 2, -19};
	const auto start = RouteLegs::Describe({0, 0}, first.path, {}, first.Wide(), Arrows, &ahead);
	Check(start.size() == 1 && Bucket(start[0]) == 0, "nor is a jog at the very start");
}

// A wall along the world's X axis at y = -5, with a doorway the body just fits through.
bool Floor(int x, int y) { return y != -5 || std::abs(x) <= 1; }
bool Body(int x, int y) { return Floor(x, y) && Floor(x - 1, y) && Floor(x + 1, y) && Floor(x, y - 1) && Floor(x, y + 1); }

void Wall() {
	// The search's own way cuts through the doorway on a diagonal.
	Walk walk;
	walk.at = {6, 0};
	walk.Go(UpLeft, 3).Go(Left, 2).Go(Up, 1).Go(UpLeft, 1).Go(UpLeft, 1).Go(UpLeft, 6).Go(Left, 1);
	const auto legs = RouteLegs::Describe({6, 0}, walk.path, {}, Body, Arrows);
	Check(Walkable({6, 0}, legs, Body), "every leg walks clear of the wall, the body and all");
	Position at{6, 0};
	bool through = false;
	for (const auto& leg : legs) {
		const Position next{at.x + leg.delta.x, at.y + leg.delta.y};
		if (at.y > -5 && next.y < -5) through = leg.delta.x == 0 && Bucket(leg) == 0;
		at = next;
	}
	Check(through, "the doorway is walked through along the world axis: up, one arrow");
	Check(at.x == walk.at.x && at.y == walk.at.y, "to where the way ends");
}

void Doorways() {
	// Along a wall, through a doorway as wide as the way, and on along the wall.
	Walk walk;
	walk.Go(Up, 10).Go(Right, 2).Go(Up, 10);
	const auto legs = Legs(walk, walk.Corridor());
	Check(legs.size() == 3, "the step through a doorway is not folded into the walk along the wall");
	Check(RouteLegs::Speak("Kashya", legs, false, {}, English)
		== "Route to Kashya, 22 units: up, 10; then right, 2; then up, 10",
		"a doorway is crossed along a world axis, said as one arrow");
	// A little off a world axis, as a leg straightened through a doorway is.
	const Position doorway{12, -3};
	Check(Radar::ScreenSector(doorway) == 2, "on the screen's 2:1 projection it leans to the screen's right");
	Check(SpokenDirection::Bucket(doorway, Arrows) == 2 && SpokenDirection::Bucket(doorway, Compass) == 2,
		"the right arrow walks it, and so it is said");
	Check(SpokenDirection::Bucket(doorway, Clock) == 3, "at 3 o'clock on the clock");
}

void Wording() {
	Walk walk;
	walk.Go(UpLeft, 20).Go(UpRight, 15);
	SpokenDirection::SetStyle(SpokenDirection::Style::Clock);
	const auto legs = Legs(walk, walk.Corridor(), {}, SpokenDirection::Style::Clock);
	Check(RouteLegs::Speak("Akara", legs, false, {}, English) == "Route to Akara, 49 units: 11 o'clock, 28; then 2 o'clock, 21",
		"the clock style names legs by their hours");
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
	Check(RouteLegs::Speak("Akara", legs, true, {}, English).ends_with(". Part of it crosses ground not seen yet"),
		"a way over ground not seen yet says so");
	Check(RouteLegs::Speak("Akara", legs, false, {}, Strings::For(Strings::Language::esES))
		== "Ruta hasta Akara, 49 unidades: arriba izquierda, 28; luego arriba derecha, 21", "Spanish wording");
	Walk winding;
	for (int i = 0; i < 4; ++i) winding.Go(UpLeft, 5).Go(UpRight, 5);
	const auto many = Legs(winding, winding.Corridor());
	Check(many.size() == 8, "a winding corridor keeps every turn");
	Check(RouteLegs::Speak("Rakanishu", many, false, {}, English).ends_with("; then up left, 7; then up right, 7; then 2 more legs"),
		"past six legs the rest is counted");
	Check(RouteLegs::Describe({0, 0}, {}, {}, Everywhere(), SpokenDirection::Style::Arrows).empty(), "no way, no legs");
	Walk back;
	back.Go(DownRight, 4);
	Check(RouteLegs::Length(Legs(back, back.Corridor())) > 5, "the length adds up the legs");
}

Position EndOf(const std::vector<Leg>& legs) {
	Position end{};
	for (const auto& leg : legs) end = {end.x + leg.delta.x, end.y + leg.delta.y};
	return end;
}

// With route-long-legs, turns at least MinLegUnits apart (a tester, 2026-10-22): a short leg
// is folded into its neighbour, never across a door.
void LongLegs() {
	// A wall across the way with a doorway one cell wide, a cell to the side of the start.
	Walk walk;
	walk.Go(Left, 1).Go(Up, 7).Go(UpRight, 8);
	const RouteLegs::Passable wall = [](int x, int y) { return y != -6 || x == -1; };
	const auto exact = RouteLegs::Describe({0, 0}, walk.path, {}, wall, Arrows);
	Check(RouteLegs::Speak("X", exact, false, {}, English) == "Route to X, 19 units: up left, 1; then up, 6; then up right, 11",
		"without it the way lines up with the doorway");
	const auto folded = RouteLegs::Describe({0, 0}, walk.path, {}, wall, Arrows, nullptr, RouteLegs::MinLegUnits);
	Check(RouteLegs::Speak("X", folded, false, {}, English) == "Route to X, 18 units: up, 7; then up right, 11",
		"with it the step into line goes into the leg heading most its way");
	const auto [ex, ey] = EndOf(exact);
	const auto [fx, fy] = EndOf(folded);
	Check(ex == fx && ey == fy, "and the way still ends where it did");

	// Two short legs in a row: the shorter goes first, and the rest is one leg.
	Walk pair;
	pair.Go(Left, 3).Go(Up, 7);
	const RouteLegs::Passable gap = [](int x, int y) { return y != -6 || (x >= -4 && x <= -2); };
	const auto both = RouteLegs::Describe({0, 0}, pair.path, {}, gap, Arrows, nullptr, RouteLegs::MinLegUnits);
	Check(both.size() == 1 && both[0].length >= RouteLegs::MinLegUnits, "no leg is left under the minimum");

	// A short leg beside a door goes into the leg on its other side.
	Walk door;
	door.Go(UpLeft, 10).Go(Up, 2).Go(Up, 2).Go(UpLeft, 10);
	// The body keeps to the way's cells; the folded line may cross the hall's floor beside them.
	const RouteLegs::Passable hall = [cells = door.cells](int x, int y) {
		for (int dy = -3; dy <= 3; ++dy)
			for (int dx = -3; dx <= 3; ++dx)
				if (cells.contains({x + dx, y + dy})) return true;
		return false;
	};
	const auto doors = RouteLegs::Describe({0, 0}, door.path, {11, 12}, door.Corridor(), Arrows, nullptr, RouteLegs::MinLegUnits, hall);
	Check(std::count_if(doors.begin(), doors.end(), [](const Leg& leg) { return leg.door; }) == 1, "the door stays a leg of its own");
	Check(std::none_of(doors.begin(), doors.end(), [](const Leg& leg) { return !leg.door && leg.length < RouteLegs::MinLegUnits; }),
		"every walked leg is at least the minimum");

	// Round a pillar (a tester, 2026-10-24, Asheara's hut): folded, the two short legs would run
	// straight into it, so they stay; with the ground clear they fold.
	Walk round;
	round.Go(DownLeft, 2).Go(UpLeft, 2);
	const RouteLegs::Passable pillar = [](int x, int y) { return !(y == 0 && (x == -2 || x == -3)); };
	const auto kept = RouteLegs::Describe({0, 0}, round.path, {}, round.Corridor(), Arrows, nullptr, RouteLegs::MinLegUnits, pillar);
	Check(kept.size() == 2, "short legs round a pillar are not folded into a line through it");
	const auto clear = RouteLegs::Describe({0, 0}, round.path, {}, round.Corridor(), Arrows, nullptr, RouteLegs::MinLegUnits, Everywhere());
	Check(clear.size() == 1, "with nothing in the way they are");

	// Distances in steps of five units, a click each.
	Walk corner;
	corner.Go(UpLeft, 20).Go(UpRight, 15);
	EntityRadar::SetUnitsPerStep(5);
	Check(RouteLegs::Speak("Akara", Legs(corner, corner.Corridor()), false, {}, English) == "Route to Akara, 10 steps: up left, 6; then up right, 4",
		"in steps the whole length and each leg are counted in steps");
	Check(EntityRadar::DistancePhrase(2, {}, English) == "1 step", "a thing nearer than a step is a step away");
	Check(EntityRadar::DistancePhrase(1, {}, English) == English.scanAdjacent, "under the player it is still here");
	EntityRadar::SetYards(true);
	Check(EntityRadar::DistancePhrase(27, {}, English) == "18 yards", "yards before steps: two thirds of a subtile each");
	Check(EntityRadar::DistancePhrase(2, {}, English) == "1 yard", "a thing nearer than a yard is a yard away");
	EntityRadar::SetYards(false);
	EntityRadar::SetUnitsPerStep(0);
	Check(EntityRadar::DistancePhrase(50, {}, English) == "50 units", "back in units");
}
}

int main() {
	EntityRadar::SetYards(false); // the phrases below are in units and steps
	LongLegs();
	Corners();
	OpenGround();
	Doors();
	Jogs();
	Wall();
	Doorways();
	Wording();
	Passed();
	return 0;
}
