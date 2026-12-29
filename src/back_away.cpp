#include "back_away.h"

#include "auto_walk.h"
#include "combat_target.h"
#include "entity_model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <queue>
#include <utility>

namespace D2RAccess::BackAway {
namespace {
double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
int Cell(double value) { return static_cast<int>(std::lround(value)); }
double Dot(Position a, Position b) { return a.x * b.x + a.y * b.y; }
Position Unit(Position from, Position to) {
	const double length = Distance(from, to);
	return length > 0 ? Position{(to.x - from.x) / length, (to.y - from.y) / length} : Position{};
}

// Costs of a step in fifths of a subtile, so that a flood needs whole numbers only.
constexpr int Straight = 5, Diagonal = 7;
constexpr int Unreached = -1;
// What is taken off a way of such steps, so that across open ground it is never longer than the
// straight line, which then is the distance; only round a wall is the way the longer one.
constexpr double Octile = 0.92;
struct Delta { int x, y, cost; };
constexpr std::array<Delta, 8> Steps{{{-1,0,Straight},{1,0,Straight},{0,-1,Straight},{0,1,Straight},
	{-1,-1,Diagonal},{1,-1,Diagonal},{-1,1,Diagonal},{1,1,Diagonal}}};

// Neither axis of an offset on screen is longer than half the screen's two halves together.
constexpr int Half = static_cast<int>((CombatTarget::Screen{}.halfWidth + CombatTarget::Screen{}.halfHeight) / 2);
constexpr int Side = 2 * Half + 1;
constexpr size_t Cells = static_cast<size_t>(Side) * Side;

// What is on screen, cell by cell, the character's cell in the middle.
struct Window {
	int x = 0, y = 0;
	std::vector<uint8_t> floor; // on screen, terrain the body fits on, of this level
	bool Inside(int cx, int cy) const { return cx >= x && cy >= y && cx < x + Side && cy < y + Side; }
	size_t Index(int cx, int cy) const { return static_cast<size_t>(cy - y) * Side + static_cast<size_t>(cx - x); }
	int X(size_t index) const { return x + static_cast<int>(index % Side); }
	int Y(size_t index) const { return y + static_cast<int>(index / Side); }
	Position At(size_t index) const { return {static_cast<double>(X(index)), static_cast<double>(Y(index))}; }
};

bool Floor(const Navigation::Grid& grid, int x, int y) {
	const auto* cell = grid.At(x, y);
	return cell && cell->body == CollisionWorld::State::Open;
}

// The least cost from `starts` to each cell `enter` lets in, cells in the order they are got to.
// Costs in hand differ by one diagonal step at most, so a ring of a few buckets keeps the order.
struct Flood { std::vector<int> cost; std::vector<int32_t> from; std::vector<size_t> order; };
template <typename Enter>
Flood Spread(const Window& window, const std::vector<size_t>& starts, Enter enter) {
	Flood flood{std::vector<int>(Cells, Unreached), std::vector<int32_t>(Cells, -1), {}};
	std::array<std::vector<size_t>, Diagonal + 1> ring;
	for (const size_t start : starts) { flood.cost[start] = 0; ring[0].push_back(start); }
	size_t empty = 0;
	for (int cost = 0; empty < ring.size(); ++cost) {
		// No step costs nothing, nor as much as the ring is long: this bucket does not grow meanwhile.
		auto& bucket = ring[static_cast<size_t>(cost) % ring.size()];
		if (bucket.empty()) { ++empty; continue; }
		empty = 0;
		for (const size_t index : bucket) {
			if (flood.cost[index] != cost) continue; // got to more cheaply since
			flood.order.push_back(index);
			const int x = window.X(index), y = window.Y(index);
			for (const auto step : Steps) {
				const int nx = x + step.x, ny = y + step.y;
				if (!window.Inside(nx, ny)) continue;
				const size_t next = window.Index(nx, ny);
				const int total = cost + step.cost;
				if ((flood.cost[next] != Unreached && flood.cost[next] <= total) || !enter(next)) continue;
				// Two corners that touch are no way through for a body.
				if (step.x && step.y && !enter(window.Index(nx, y)) && !enter(window.Index(x, ny))) continue;
				flood.cost[next] = total;
				flood.from[next] = static_cast<int32_t>(index);
				ring[static_cast<size_t>(total) % ring.size()].push_back(next);
			}
		}
		bucket.clear();
	}
	return flood;
}

// One enemy as the search sees it: how far off each cell is, in a straight line and on foot.
struct Threat {
	Position at{};
	double share = 0;
	double here = 0;       // the straight line from the player
	std::vector<int> foot; // Flood::cost from where it stands
	int footHere = Unreached;
	// Round a wall it is as far off as the way round is long.
	double Off(double line, int cost) const { return cost == Unreached ? line : std::max(line, cost * Octile / Straight); }
	double Off(const Window& window, size_t index) const { return Off(Distance(window.At(index), at), foot[index]); }
	double Now() const { return Off(here, footHere); }
	// Whether the player would be nearer to it there than now, by more than `slack`: in a straight
	// line, and on foot as well unless it would see them. With a wall between, a way that turns back
	// beside itself comes no nearer.
	bool Nearer(const CollisionWorld::World& world, const Window& window, size_t index, double slack) const {
		const Position place = window.At(index);
		if (Distance(place, at) >= here - slack) return false;
		if (footHere == Unreached || foot[index] == Unreached) return true;
		return foot[index] < footHere - slack * Straight || EntityModel::LineOfSight(world, at, place);
	}
};

Window See(const Ground& ground, Position player) {
	Window window{Cell(player.x) - Half, Cell(player.y) - Half, std::vector<uint8_t>(Cells, 0)};
	std::vector<uint8_t> level;
	if (ground.rooms) {
		level.assign(Cells, 0);
		for (const auto& room : *ground.rooms) {
			const auto bounds = NativeRooms::Subtiles(room);
			for (int y = std::max(window.y, bounds.minY); y < std::min(window.y + Side, bounds.maxY); ++y)
				for (int x = std::max(window.x, bounds.minX); x < std::min(window.x + Side, bounds.maxX); ++x) level[window.Index(x, y)] = 1;
		}
		// A list that does not hold the room the player is in tells nothing.
		if (!level[window.Index(Cell(player.x), Cell(player.y))]) level.clear();
	}
	for (size_t index = 0; index < Cells; ++index)
		window.floor[index] = CombatTarget::OnScreen(player, window.At(index)) && (level.empty() || level[index])
			&& Floor(ground.grid, window.X(index), window.Y(index));
	return window;
}

std::vector<Threat> Weigh(const Window& window, Position player, std::vector<Foe> foes, const Settings& settings) {
	std::stable_sort(foes.begin(), foes.end(), [&](const Foe& a, const Foe& b) {
		return a.target != b.target ? a.target : Distance(a.at, player) < Distance(b.at, player); });
	if (foes.size() > settings.most) foes.resize(settings.most);
	const size_t origin = window.Index(Cell(player.x), Cell(player.y));
	std::vector<Threat> threats;
	double others = 0;
	for (const auto& foe : foes) {
		Threat threat{foe.at, 0, Distance(foe.at, player)};
		// The nearer the more it matters, but no difference is made between two that are both upon the player.
		threat.share = 1 / std::max(threat.here, 2.0);
		if (!foe.target) others += threat.share;
		// A thing's own cells may be shut by it: its way begins beside it too.
		std::vector<size_t> starts;
		const int x = Cell(foe.at.x), y = Cell(foe.at.y);
		for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx)
			if (window.Inside(x + dx, y + dy) && ((!dx && !dy) || window.floor[window.Index(x + dx, y + dy)])) starts.push_back(window.Index(x + dx, y + dy));
		threat.foot = Spread(window, starts, [&](size_t index) { return window.floor[index] || index == origin; }).cost;
		threat.footHere = threat.foot[origin];
		threats.push_back(std::move(threat));
	}
	const bool target = foes.front().target;
	for (size_t i = 0; i < threats.size(); ++i)
		threats[i].share = foes[i].target ? (others > 0 ? settings.targetShare : 1)
			: (target ? 1 - settings.targetShare : 1) * threats[i].share / others;
	return threats;
}

// For each cell got to: how near the enemies the way on from it has to pass, that is to the edge of the
// screen, where nobody can see that it ends. Below zero: nothing leads on, as from a dead end, or in a room
// all of which is in view.
std::vector<double> WaysOn(const Ground& ground, Position player, const Window& window, const Flood& reached, const std::vector<double>& off) {
	std::vector<double> best(Cells, -1);
	std::priority_queue<std::pair<double, size_t>> queue;
	for (const size_t index : reached.order)
		for (const auto step : Steps) {
			const int x = window.X(index) + step.x, y = window.Y(index) + step.y;
			if (CombatTarget::OnScreen(player, {static_cast<double>(x), static_cast<double>(y)}) || !Floor(ground.grid, x, y)) continue;
			best[index] = off[index];
			queue.push({off[index], index});
			break;
		}
	while (!queue.empty()) {
		const auto [value, index] = queue.top();
		queue.pop();
		if (value < best[index]) continue;
		for (const auto step : Steps) {
			const int x = window.X(index) + step.x, y = window.Y(index) + step.y;
			if (!window.Inside(x, y)) continue;
			const size_t next = window.Index(x, y);
			if (reached.cost[next] == Unreached) continue;
			const double through = std::min(value, off[next]);
			if (through <= best[next]) continue;
			best[next] = through;
			queue.push({through, next});
		}
	}
	return best;
}

// How much of the ground round a cell is floor, from 0 to 1.
double Room(const Navigation::Grid& grid, int x, int y) {
	int open = 0, looked = 0;
	for (int dy = -4; dy <= 4; dy += 2) for (int dx = -4; dx <= 4; dx += 2) { ++looked; open += Floor(grid, x + dx, y + dy); }
	return static_cast<double>(open) / looked;
}
}

std::optional<Way> Choose(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond,
	const Way* last, const Settings& settings) {
	const auto& world = ground.world;
	if (foes.empty() || ground.grid.cells.empty()) return std::nullopt;
	const Position player{std::round(world.player.x), std::round(world.player.y)};
	const Window window = See(ground, player);
	const size_t origin = window.Index(Cell(player.x), Cell(player.y));
	const auto threats = Weigh(window, player, foes, settings);

	// Every cell on screen got to without coming nearer to any of them, and so every way below.
	enum : uint8_t { NotAsked, May, MayNot };
	std::vector<uint8_t> asked(Cells, NotAsked);
	const auto reached = Spread(window, {origin}, [&](size_t index) {
		if (asked[index] != NotAsked) return asked[index] == May;
		const bool may = window.floor[index] && world.Body(window.X(index), window.Y(index), CollisionWorld::Layer::Movement) == CollisionWorld::State::Open
			&& std::none_of(threats.begin(), threats.end(), [&](const Threat& threat) { return threat.Nearer(world, window, index, settings.slack); });
		asked[index] = may ? May : MayNot;
		return may;
	});
	std::vector<double> off(Cells, 0); // the nearest enemy's distance
	for (const size_t index : reached.order) {
		off[index] = std::numeric_limits<double>::max();
		for (const auto& threat : threats) off[index] = std::min(off[index], threat.Off(window, index));
	}
	const auto on = WaysOn(ground, player, window, reached, off);
	// Where each way is `stretch` along, or its end.
	std::vector<size_t> bend(Cells, origin);
	for (const size_t index : reached.order)
		if (index != origin) {
			const auto from = static_cast<size_t>(reached.from[index]);
			bend[index] = reached.cost[from] >= settings.stretch * Straight ? bend[from] : index;
		}

	struct Place { size_t index = 0; double score = 0, gain = 0; };
	const auto judge = [&](size_t index) -> std::optional<Place> {
		const double length = static_cast<double>(reached.cost[index]) / Straight;
		if (reached.cost[index] == Unreached || length < settings.shortest) return std::nullopt;
		Place place{index};
		for (const auto& threat : threats) {
			if (threat.Nearer(world, window, index, 0)) return std::nullopt;
			place.gain += threat.share * (threat.Off(window, index) - threat.Now());
		}
		if (place.gain < (last ? settings.keepGain : settings.startGain)) return std::nullopt;
		place.score = place.gain - settings.lengthCost * length + settings.roomWorth * Room(ground.grid, window.X(index), window.Y(index));
		place.score -= on[index] < 0 ? settings.pocketMost : std::min(settings.pocketMost, settings.pocketCost * std::max(0.0, off[index] - on[index]));
		const Position at = window.At(index);
		for (const auto& foe : beyond) place.score -= 0.3 * std::clamp(Distance(player, foe.at) - Distance(at, foe.at), 0.0, 10.0);
		if (last) place.score -= settings.turnCost * (1 - Dot(Unit(player, window.At(bend[index])), last->heading));
		return place;
	};
	std::optional<Place> best;
	for (const size_t index : reached.order) {
		if (reached.cost[index] > settings.leg * Straight) break;
		if (const auto place = judge(index); place && (!best || place->score > best->score)) best = place;
	}
	if (last && Distance(player, last->goal) > settings.nearly && window.Inside(Cell(last->goal.x), Cell(last->goal.y)))
		if (const auto kept = judge(window.Index(Cell(last->goal.x), Cell(last->goal.y))); kept && (!best || best->score <= kept->score + settings.change))
			best = kept;
	if (!best) return std::nullopt;

	Way way{window.At(best->index), Unit(player, window.At(bend[best->index])), {}, best->gain};
	std::vector<Position> path;
	for (size_t index = best->index; index != origin; index = static_cast<size_t>(reached.from[index])) path.push_back(window.At(index));
	std::reverse(path.begin(), path.end());
	// As far as one order goes: a straight line that cuts no corner past an enemy either.
	const auto open = [&](Position to) {
		const int steps = static_cast<int>(std::max(std::abs(to.x - player.x), std::abs(to.y - player.y)));
		for (int i = 1; i <= steps; ++i)
			if (reached.cost[window.Index(Cell(player.x + (to.x - player.x) * i / steps), Cell(player.y + (to.y - player.y) * i / steps))] == Unreached) return false;
		return AutoWalk::Straight(world, player, to, CollisionWorld::Layer::Movement);
	};
	size_t along = 1;
	for (size_t i = 1; i < path.size() && Distance(player, path[i]) <= settings.order; ++i) if (open(path[i])) along = i + 1;
	path.resize(along);
	way.leg = std::move(path);
	return way;
}

Position Clear(Position player, const std::vector<Foe>& foes) {
	constexpr int Headings = 16;
	constexpr double Hop = 20; // far enough to be past a ring round the player
	Position best{};
	double farthest = -1;
	for (int i = 0; i < Headings && !foes.empty(); ++i) {
		const double turn = 2 * std::numbers::pi * i / Headings;
		const Position heading{std::cos(turn), std::sin(turn)};
		const Position there{player.x + heading.x * Hop, player.y + heading.y * Hop};
		double nearest = std::numeric_limits<double>::max(), target = 0;
		for (const auto& foe : foes) {
			nearest = std::min(nearest, Distance(there, foe.at));
			if (foe.target) target = Distance(there, foe.at);
		}
		if (nearest + target > farthest) { farthest = nearest + target; best = heading; }
	}
	return best;
}

void Watch::Look(Position player, const std::vector<Foe>& seen, const std::vector<uint32_t>& alive, uint64_t now) {
	for (const auto& foe : seen) {
		const auto known = std::find_if(known_.begin(), known_.end(), [&](const Known& other) { return other.foe.id == foe.id; });
		if (known == known_.end()) known_.push_back({foe, now});
		else { known->foe = foe; known->seenMs = now; }
	}
	std::erase_if(known_, [&](const Known& known) {
		return now - known.seenMs > RememberMs || (known.seenMs != now && std::find(alive.begin(), alive.end(), known.foe.id) == alive.end()); });
	for (auto& known : known_) known.near = Distance(player, known.foe.at) <= (known.near ? StillNear : Near);
	const bool any = std::any_of(known_.begin(), known_.end(), [](const Known& known) { return known.near; });
	foes_.clear();
	beyond_.clear();
	for (const auto& known : known_) (!any || known.near ? foes_ : beyond_).push_back(known.foe);
}

Course::Step Course::Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now,
	const Settings& settings) {
	const Position player = ground.world.player;
	way_ = Choose(ground, foes, beyond, Last(), settings);
	const bool first = !std::exchange(looked_, true);
	Step step{Last()};
	if (!way_) {
		turned_ = false;
		if (!corneredMs_) corneredMs_ = now;
		if (!saidCornered_ && (first || now - corneredMs_ >= CorneredMs)) {
			saidCornered_ = true;
			corneredAt_ = player;
			said_ = {}; // the next way is said, whichever it is
			step.say = Say::Cornered;
		}
		return step;
	}
	corneredMs_ = 0;
	if (saidCornered_ && Distance(player, corneredAt_) >= CorneredAgain) saidCornered_ = false;
	const bool none = said_.x == 0 && said_.y == 0;
	const bool turned = none || Dot(said_, way_->heading) < std::cos(Turned);
	// Two looks in a row, so that a step round something is not told as a turn.
	if (turned && (none || (turned_ && now - saidMs_ >= SayAgainMs))) {
		// The heading itself may lie near the edge of what its word covers.
		const double eighth = std::numbers::pi / 4, turn = std::round(std::atan2(way_->heading.y, way_->heading.x) / eighth) * eighth;
		said_ = {std::cos(turn), std::sin(turn)};
		saidMs_ = now;
		turned_ = false;
		step.say = Say::Direction;
	} else turned_ = turned;
	return step;
}
}
