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
// Costs in hand differ by one step at most, price and all, so a ring of that many buckets keeps the order.
struct Flood { std::vector<int> cost; std::vector<int32_t> from; std::vector<size_t> order; };
struct Free { int operator()(size_t, size_t) const { return 0; } };
// `price(from, to)`: what a step costs beyond its length, `dearest` at most.
template <int Dearest = 0, typename Enter, typename Price = Free>
Flood Spread(const Window& window, const std::vector<size_t>& starts, Enter enter, Price price = {}) {
	Flood flood{std::vector<int>(Cells, Unreached), std::vector<int32_t>(Cells, -1), {}};
	std::array<std::vector<size_t>, Diagonal + Dearest + 1> ring;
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
				int total = cost + step.cost;
				if constexpr (Dearest > 0) total += std::min(Dearest, price(index, next));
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
	uint32_t id = 0;
	double tough = 1;
	Position at{};
	double share = 0;
	double here = 0;       // the straight line from the player
	std::vector<int> foot; // Flood::cost from where it stands
	int footHere = Unreached;
	// Round a wall it is as far off as the way round is long.
	double Off(double line, int cost) const { return cost == Unreached ? line : std::max(line, cost * Octile / Straight); }
	double Off(const Window& window, size_t index) const { return Off(Distance(window.At(index), at), foot.empty() ? Unreached : foot[index]); }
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
		Threat threat{foe.id, foe.tough, foe.at, 0, Distance(foe.at, player)};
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
// `exit`: which of the cells beside floor off the screen count as leading on.
template <typename Exit>
std::vector<double> WaysOn(const Ground& ground, Position player, const Window& window, const Flood& reached, const std::vector<double>& off, Exit exit) {
	std::vector<double> best(Cells, -1);
	std::priority_queue<std::pair<double, size_t>> queue;
	for (const size_t index : reached.order)
		for (const auto step : Steps) {
			const int x = window.X(index) + step.x, y = window.Y(index) + step.y;
			if (CombatTarget::OnScreen(player, {static_cast<double>(x), static_cast<double>(y)}) || !Floor(ground.grid, x, y)) continue;
			if (!exit(index)) break;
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

// Whether floor off the screen is right beside a cell.
bool AtEdge(const Ground& ground, Position player, const Window& window, size_t index) {
	return std::any_of(Steps.begin(), Steps.end(), [&](const Delta& step) {
		const int x = window.X(index) + step.x, y = window.Y(index) + step.y;
		return !CombatTarget::OnScreen(player, {static_cast<double>(x), static_cast<double>(y)}) && Floor(ground.grid, x, y);
	});
}
// Whether any way leads off the screen from here, enemies left out of account. An enemy's way on foot to the
// player has been over all that ground already.
bool LeadsOff(const Ground& ground, Position player, const Window& window, size_t origin, const std::vector<Threat>& threats) {
	const auto at = [&](size_t index) { return AtEdge(ground, player, window, index); };
	for (const auto& threat : threats)
		if (threat.footHere != Unreached) {
			for (size_t index = 0; index < Cells; ++index)
				if (threat.foot[index] != Unreached && at(index)) return true;
			return false;
		}
	const auto reached = Spread(window, {origin}, [&](size_t index) { return window.floor[index] != 0; });
	return std::any_of(reached.order.begin(), reached.order.end(), at);
}

// The corners of the smallest outline round the enemies, in turn (Andrew's monotone chain).
std::vector<Position> Hull(const std::vector<Foe>& foes) {
	std::vector<Position> points;
	for (const auto& foe : foes) points.push_back(foe.at);
	std::sort(points.begin(), points.end(), [](Position a, Position b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
	if (points.size() < 3) return {};
	const auto turns = [](Position o, Position a, Position b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); };
	std::vector<Position> hull;
	for (int half = 0; half < 2; ++half) {
		const size_t keep = hull.size();
		for (const auto point : points) {
			while (hull.size() >= keep + 2 && turns(hull[hull.size() - 2], hull.back(), point) <= 0) hull.pop_back();
			hull.push_back(point);
		}
		hull.pop_back();
		std::reverse(points.begin(), points.end());
	}
	return hull.size() < 3 ? std::vector<Position>{} : hull;
}
// An outline with no inside, as of two enemies or three in a row, has everything outside it.
bool Outside(const std::vector<Position>& hull, Position at) {
	for (size_t i = 0; i < hull.size(); ++i) {
		const Position a = hull[i], b = hull[(i + 1) % hull.size()];
		if ((b.x - a.x) * (at.y - a.y) - (b.y - a.y) * (at.x - a.x) < 0) return true;
	}
	return hull.empty();
}

// Enemies on every side: no arc free of their bearings is as wide as this.
bool Around(Position player, const std::vector<Foe>& foes) {
	constexpr double Open = 225 * std::numbers::pi / 180; // three neighbouring direction words leave more than this free
	std::vector<double> bearings;
	for (const auto& foe : foes) bearings.push_back(std::atan2(foe.at.y - player.y, foe.at.x - player.x));
	std::sort(bearings.begin(), bearings.end());
	double widest = bearings.front() + 2 * std::numbers::pi - bearings.back();
	for (size_t i = 1; i < bearings.size(); ++i) widest = std::max(widest, bearings[i] - bearings[i - 1]);
	return widest < Open;
}

// One look's search. The floods it asks for share what `Weigh` found of the enemies.
class Search {
public:
	Search(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, const Found* last, const Settings& settings)
		: ground_(ground), foes_(foes), beyond_(beyond), last_(last), settings_(settings),
		player_{std::round(ground.world.player.x), std::round(ground.world.player.y)}, window_(See(ground, player_)),
		origin_(window_.Index(Cell(player_.x), Cell(player_.y))), threats_(Weigh(window_, player_, foes, settings)) {}

	Found Run() {
		if (auto open = Open()) return *open;
		Zones();
		hull_ = Hull(foes_);
		leadsOff_ = LeadsOff(ground_, player_, window_, origin_, threats_);
		if (auto gap = Gap()) return *gap;
		if (auto cut = Cut()) return *cut;
		return {};
	}

private:
	// A flood and what is known of the places it got to.
	struct Reached {
		Flood flood;
		std::vector<double> off;      // the nearest enemy's distance
		std::vector<double> on;       // WaysOn
		std::vector<double> onKnown;  // the same toward ground seen before; empty when none leads there
		std::vector<size_t> bend;     // where each way is `stretch` along, or its end
		std::vector<int> paid;        // what the way there cost beyond its length
	};
	struct Place { size_t index = 0; double score = 0, gain = 0; };

	// `headings`: whether a way is to be taken from it, and not only a place judged.
	Reached Survey(Flood flood, std::vector<int> paid = {}, bool headings = true) const {
		Reached reached{std::move(flood), std::vector<double>(Cells, 0), {}, {}, std::vector<size_t>(Cells, origin_), std::move(paid)};
		for (const size_t index : reached.flood.order) {
			reached.off[index] = std::numeric_limits<double>::max();
			for (const auto& threat : threats_) reached.off[index] = std::min(reached.off[index], threat.Off(window_, index));
		}
		reached.on = WaysOn(ground_, player_, window_, reached.flood, reached.off, [](size_t) { return true; });
		if (ground_.known) {
			bool any = false;
			auto onKnown = WaysOn(ground_, player_, window_, reached.flood, reached.off, [&](size_t index) {
				const Position at = window_.At(index), out = Unit(player_, at);
				const bool known = ground_.known({at.x + out.x * settings_.pastEdge, at.y + out.y * settings_.pastEdge});
				any = any || known;
				return known;
			});
			// Nothing known leads on: all places are alike in that, and none pays.
			if (any) reached.onKnown = std::move(onKnown);
		}
		for (const size_t index : reached.flood.order)
			if (headings && index != origin_) {
				const auto from = static_cast<size_t>(reached.flood.from[index]);
				reached.bend[index] = Length(reached, from) >= settings_.stretch ? reached.bend[from] : index;
			}
		return reached;
	}
	static double Length(const Reached& reached, size_t index) {
		return static_cast<double>(reached.flood.cost[index] - (reached.paid.empty() ? 0 : reached.paid[index])) / Straight;
	}
	// A place as it scores, if it leaves the enemies at least `least` farther off. `way`: the way being taken. Nothing
	// too when it can't score above `beat`, which is asked before what is dear to look up.
	std::optional<Place> Judge(const Reached& reached, size_t index, double least, const Way* way,
		double beat = std::numeric_limits<double>::lowest()) const {
		if (reached.flood.cost[index] == Unreached) return std::nullopt;
		const double length = Length(reached, index);
		if (length < settings_.shortest) return std::nullopt;
		Place place{index};
		for (const auto& threat : threats_) place.gain += threat.share * (threat.Off(window_, index) - threat.Now());
		if (place.gain < least || place.gain - settings_.lengthCost * length + settings_.roomWorth <= beat) return std::nullopt;
		place.score = place.gain - settings_.lengthCost * length + settings_.roomWorth * Room(ground_.grid, window_.X(index), window_.Y(index));
		const double on = reached.on[index], off = reached.off[index];
		place.score -= on < 0 ? settings_.pocketMost : std::min(settings_.pocketMost, settings_.pocketCost * std::max(0.0, off - on));
		if (!reached.onKnown.empty() && on >= 0) {
			const double known = reached.onKnown[index];
			place.score -= known < 0 ? settings_.unseenCost : std::min(settings_.unseenCost, settings_.pocketCost * std::max(0.0, on - known));
		}
		const Position at = window_.At(index);
		for (const auto& foe : beyond_) place.score -= 0.3 * std::clamp(Distance(player_, foe.at) - Distance(at, foe.at), 0.0, 10.0);
		if (way) place.score -= settings_.turnCost * (1 - Dot(Unit(player_, window_.At(reached.bend[index])), way->heading));
		return place;
	}
	bool Nearer(size_t index) const {
		return std::any_of(threats_.begin(), threats_.end(), [&](const Threat& threat) { return threat.Nearer(ground_.world, window_, index, 0); });
	}
	// The best of the places `judge` takes within a leg, or the one being gone to while nothing is clearly better.
	template <typename Judged>
	std::optional<Place> Best(const Reached& reached, const Way* way, Judged judge) const {
		std::optional<Place> best;
		for (const size_t index : reached.flood.order) {
			if (reached.flood.cost[index] > settings_.leg * Straight) break;
			if (const auto place = judge(index); place && (!best || place->score > best->score)) best = place;
		}
		if (way && Distance(player_, way->goal) > settings_.nearly && window_.Inside(Cell(way->goal.x), Cell(way->goal.y)))
			if (const auto kept = judge(window_.Index(Cell(way->goal.x), Cell(way->goal.y))); kept && (!best || best->score <= kept->score + settings_.change))
				best = kept;
		return best;
	}
	Way To(const Reached& reached, const Place& best) const {
		Way way{window_.At(best.index), Unit(player_, window_.At(reached.bend[best.index])), {}, best.gain};
		std::vector<Position> path;
		for (size_t index = best.index; index != origin_; index = static_cast<size_t>(reached.flood.from[index])) path.push_back(window_.At(index));
		std::reverse(path.begin(), path.end());
		// As far as one order goes: a straight line that cuts no corner past an enemy either.
		const auto open = [&](Position to) {
			const int steps = static_cast<int>(std::max(std::abs(to.x - player_.x), std::abs(to.y - player_.y)));
			for (int i = 1; i <= steps; ++i)
				if (reached.flood.cost[window_.Index(Cell(player_.x + (to.x - player_.x) * i / steps), Cell(player_.y + (to.y - player_.y) * i / steps))] == Unreached) return false;
			return AutoWalk::Straight(ground_.world, player_, to, CollisionWorld::Layer::Movement);
		};
		size_t along = 1;
		for (size_t i = 1; i < path.size() && Distance(player_, path[i]) <= settings_.order; ++i) if (open(path[i])) along = i + 1;
		path.resize(along);
		way.leg = std::move(path);
		return way;
	}
	bool Fits(size_t index) const {
		return window_.floor[index] && ground_.world.Body(window_.X(index), window_.Y(index), CollisionWorld::Layer::Movement) == CollisionWorld::State::Open;
	}
	const Way* Taken() const { return last_ && last_->way ? &*last_->way : nullptr; }
	double Least(Out kind) const { return last_ && last_->out == kind ? settings_.keepGain : settings_.startGain; }

	// Every cell on screen got to without coming nearer to any of them, and so every way over it.
	std::optional<Found> Open() const {
		enum : uint8_t { NotAsked, May, MayNot };
		std::vector<uint8_t> asked(Cells, NotAsked);
		const auto reached = Survey(Spread(window_, {origin_}, [&](size_t index) {
			if (asked[index] != NotAsked) return asked[index] == May;
			const bool may = Fits(index) && std::none_of(threats_.begin(), threats_.end(),
				[&](const Threat& threat) { return threat.Nearer(ground_.world, window_, index, settings_.slack); });
			asked[index] = may ? May : MayNot;
			return may;
		}));
		const auto best = Best(reached, Taken(), [&](size_t index) -> std::optional<Place> {
			const auto place = Judge(reached, index, Least(Out::Open), Taken());
			return place && !Nearer(index) ? place : std::nullopt;
		});
		if (!best) return std::nullopt;
		return Found{Out::Open, To(reached, *best)};
	}

	// Who shuts ground to a way out. Those not weighed, and those off the screen, do so by the straight line.
	void Zones() {
		const auto straight = [&](const Foe& foe) { shutters_.push_back({foe.id, foe.tough, foe.at, 0, Distance(foe.at, player_)}); };
		for (const auto& threat : threats_)
			// One with no way on foot to the player can't shut a way.
			if (threat.footHere != Unreached || !CombatTarget::OnScreen(player_, threat.at)) shutters_.push_back(threat);
		for (const auto& foe : foes_)
			if (std::none_of(threats_.begin(), threats_.end(), [&](const Threat& threat) { return threat.id == foe.id; })) straight(foe);
		for (const auto& foe : beyond_) straight(foe);
		// A gap is entered with room to spare, and given up only when the body no longer fits.
		closing_ = last_ && last_->out == Out::Gap ? 0 : settings_.closing;
		owner_.assign(Cells, Unasked);
	}
	// The nearest enemy whose zone a cell is in, or -1. Nothing the player is as near to is in one, or an enemy at
	// arm's length would pin the search.
	int Owner(size_t index) {
		if (owner_[index] != Unasked) return owner_[index];
		const double need = settings_.fit + closing_ * Distance(player_, window_.At(index));
		int owner = -1;
		double nearest = std::numeric_limits<double>::max();
		const Position at = window_.At(index);
		for (size_t i = 0; i < shutters_.size(); ++i) {
			const auto& threat = shutters_[i];
			// Never nearer than the straight line, which is quick to rule out: this is asked of every cell for every enemy.
			const double dx = at.x - threat.at.x, dy = at.y - threat.at.y;
			if (dx * dx + dy * dy >= need * need) continue;
			const double off = threat.Off(window_, index);
			// The one chosen to be cut through comes before any nearer one, or a neighbour's step would change the choice.
			const double rank = last_ && threat.id == last_->through && last_->out == Out::Cut ? -1 : off;
			if (off < need && off < threat.Now() && rank < nearest) { nearest = rank; owner = static_cast<int>(i); }
		}
		return owner_[index] = owner;
	}
	// A way out ends nearer to nobody, or outside them all: from off the middle the flanks of a far gap end nearer.
	bool OutOfThem(size_t index) const { return Outside(hull_, window_.At(index)) || !Nearer(index); }

	std::optional<Found> Gap() {
		const auto reached = Survey(Spread(window_, {origin_}, [&](size_t index) { return Fits(index) && Owner(index) < 0; }));
		// The tightest point of the way to each cell.
		std::vector<double> tight(Cells, std::numeric_limits<double>::max());
		for (const size_t index : reached.flood.order)
			if (index != origin_) {
				tight[index] = tight[static_cast<size_t>(reached.flood.from[index])];
				for (const auto& threat : shutters_) tight[index] = std::min(tight[index], threat.Off(window_, index));
			}
		const auto best = Best(reached, Taken(), [&](size_t index) -> std::optional<Place> {
			auto place = Judge(reached, index, Least(Out::Gap), Taken());
			// Nobody is run through a ring into a pocket.
			if (!place || !OutOfThem(index) || (leadsOff_ && reached.on[index] < 0)) return std::nullopt;
			place->score -= settings_.narrowCost * std::max(0.0, settings_.roomy - tight[index]);
			return place;
		});
		if (!best) return std::nullopt;
		return Found{Out::Gap, To(reached, *best), 0, false, tight[best->index]};
	}

	// Whether only enemies' own stamps, which a blow removes, keep the body off a cell.
	bool ShutByThemAlone(size_t index) const {
		for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
			if ((dx || dy) && !CollisionWorld::InBody(ground_.world.bodyPattern, dx, dy)) continue;
			const int x = window_.X(index) + dx, y = window_.Y(index) + dy;
			if (ground_.world.Cell(x, y, CollisionWorld::Layer::Movement) != CollisionWorld::State::Blocked) continue;
			// A live stamp can sit a cell off where its unit is drawn (collision_world.h LeftMarkers).
			if (std::none_of(shutters_.begin(), shutters_.end(), [&](const Threat& threat) {
				return std::abs(Cell(threat.at.x) - x) <= 1 && std::abs(Cell(threat.at.y) - y) <= 1; })) return false;
		}
		return true;
	}
	std::optional<Found> Cut() {
		constexpr int Dearest = 40 * Straight; // above what any enemy costs
		// The one chosen before is the cheaper to go through by what another has to be better, so it stays until then.
		const uint32_t chosen = last_ && last_->out == Out::Cut ? last_->through : 0;
		const auto price = [&](size_t from, size_t to) {
			const int owner = Owner(to);
			if (owner < 0 || owner == Owner(from)) return 0;
			const auto& threat = shutters_[static_cast<size_t>(owner)];
			const double subtiles = settings_.cutPrice * threat.tough - (threat.id == chosen ? settings_.cutChange : 0);
			return std::clamp(static_cast<int>(std::lround(subtiles * Straight)), 0, Dearest);
		};
		enum : uint8_t { NotAsked, May, MayNot };
		std::vector<uint8_t> asked(Cells, NotAsked);
		auto flood = Spread<Dearest>(window_, {origin_}, [&](size_t index) {
			if (asked[index] == NotAsked) asked[index] = window_.floor[index] && ShutByThemAlone(index) ? May : MayNot;
			return asked[index] == May;
		}, price);
		// What each way paid, and the first enemy on it.
		std::vector<int> paid(Cells, 0), first(Cells, -1);
		for (const size_t index : flood.order)
			if (index != origin_) {
				const auto from = static_cast<size_t>(flood.from[index]);
				paid[index] = paid[from] + price(from, index);
				first[index] = first[from] >= 0 ? first[from] : Owner(index);
			}
		const auto reached = Survey(std::move(flood), std::move(paid), false);
		std::optional<Place> best;
		for (const size_t index : reached.flood.order) {
			if (first[index] < 0) continue;
			// Nobody runs to this place, so it may be as far as the screen goes, and a way that leads off it is one
			// however little it gains.
			const bool edge = reached.on[index] >= 0 && AtEdge(ground_, player_, window_, index);
			if (leadsOff_ && reached.on[index] < 0) continue;
			const double cost = static_cast<double>(reached.paid[index]) / Straight;
			auto place = Judge(reached, index, edge ? std::numeric_limits<double>::lowest() : Least(Out::Cut), nullptr,
				best ? best->score + cost : std::numeric_limits<double>::lowest());
			if (!place || !OutOfThem(index)) continue;
			place->score -= cost;
			if (!best || place->score > best->score) best = place;
		}
		if (!best) return std::nullopt;
		return Found{Out::Cut, std::nullopt, shutters_[static_cast<size_t>(first[best->index])].id, Around(player_, foes_)};
	}
	static constexpr int Unasked = -2;
	const Ground& ground_;
	const std::vector<Foe>& foes_;
	const std::vector<Foe>& beyond_;
	const Found* last_;
	const Settings& settings_;
	const Position player_;
	const Window window_;
	const size_t origin_;
	const std::vector<Threat> threats_;
	std::vector<Threat> shutters_;
	std::vector<int> owner_;
	std::vector<Position> hull_;
	double closing_ = 0;
	bool leadsOff_ = false;
};
}

Found Find(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, const Found* last, const Settings& settings) {
	if (foes.empty() || ground.grid.cells.empty()) return {};
	return Search(ground, foes, beyond, last, settings).Run();
}

std::optional<Way> Choose(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond,
	const Way* last, const Settings& settings) {
	std::optional<Found> before;
	if (last) before = Found{Out::Open, *last};
	auto found = Find(ground, foes, beyond, before ? &*before : nullptr, settings);
	if (found.out != Out::Open) return std::nullopt;
	return std::move(found.way);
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
}
