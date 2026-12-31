#include "auto_walk.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::AutoWalk {
namespace {
double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
int Cell(double value) { return static_cast<int>(std::lround(value)); }
bool SameCell(Position a, Position b) { return Cell(a.x) == Cell(b.x) && Cell(a.y) == Cell(b.y); }
}

bool Straight(const CollisionWorld::World& world, Position from, Position to, CollisionWorld::Layer layer) {
	const int x0 = Cell(from.x), y0 = Cell(from.y), x1 = Cell(to.x), y1 = Cell(to.y);
	const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
	int previousX = x0, previousY = y0;
	for (int i = 1; i <= steps; ++i) {
		const int x = x0 + static_cast<int>(std::lround(static_cast<double>(x1 - x0) * i / steps));
		const int y = y0 + static_cast<int>(std::lround(static_cast<double>(y1 - y0) * i / steps));
		if (world.Body(x, y, layer) != CollisionWorld::State::Open) return false;
		// A diagonal step between two walls' corners is no way through for a body.
		if (x != previousX && y != previousY
			&& world.Body(x, previousY, layer) != CollisionWorld::State::Open
			&& world.Body(previousX, y, layer) != CollisionWorld::State::Open) return false;
		previousX = x;
		previousY = y;
	}
	return true;
}

Position Leg(const CollisionWorld::World& world, const std::vector<Position>& path, const Settings& settings) {
	Position leg = path.front();
	for (const auto point : path) {
		if (Distance(world.player, point) > settings.reach) break;
		if (Straight(world, world.player, point, settings.layer)) leg = point;
	}
	return leg;
}

void Walker::Start() {
	*this = {};
	active_ = true;
}

void Walker::Lose(uint64_t now) {
	if (ordered_ && !lostMs_) lostMs_ = now;
}

Step Walker::Tick(const CollisionWorld::World& world, const std::vector<Position>& path, uint64_t now, const Settings& settings,
	double remaining, bool standing) {
	Step step;
	if (!active_ || path.empty()) return step;
	const bool lost = lostMs_ != 0;
	if (lost) {
		const uint64_t gone = now - std::exchange(lostMs_, 0);
		anchorMs_ += gone;
		wanderMs_ += gone;
		headwayMs_ += gone;
	}
	if (!ordered_ || Distance(world.player, anchor_) >= settings.stallDistance) {
		// Ground covered since the anchor: the walk is alive.
		if (ordered_) stalls_ = 0;
		anchor_ = world.player;
		anchorMs_ = now;
	}
	const double left = remaining >= 0 ? remaining : static_cast<double>(path.size());
	if (!ordered_ || Distance(world.player, wanderFrom_) > settings.wanderRadius || left <= wanderLeft_ - settings.wanderSteps
		|| left >= wanderLeft_ + settings.regrowSteps) {
		wanderFrom_ = world.player;
		wanderLeft_ = left;
		wanderMs_ = now;
	}
	if (!ordered_ || left <= headwayFrom_ - settings.headwaySteps || left >= headwayFrom_ + settings.regrowSteps) {
		headwayFrom_ = left;
		headwayMs_ = now;
	}
	const auto lasted = [&](uint64_t since, uint64_t ms) { return ordered_ && ms && now >= since && now - since >= ms; };
	if (lasted(wanderMs_, settings.wanderMs) || lasted(headwayMs_, settings.headwayMs)) {
		step.event = Event::Blocked;
		step.stall = lasted(wanderMs_, settings.wanderMs) ? Stall::Wander : Stall::Headway;
		return step;
	}
	const Position leg = Leg(world, path, settings);
	setOut_ |= ordered_ && Distance(world.player, orderedAt_) >= settings.stallDistance;
	// Elsewhere than where it was ordered from. One that set out and is back there has got nowhere: the game took the step back.
	const bool moved = setOut_ && Distance(world.player, orderedAt_) >= settings.stallDistance;
	// Not after a blow: then it stood because it was hit.
	if (settings.againBlocks && standing && moved && !lost && !noted_ && Distance(world.player, order_) > settings.stallDistance) {
		noted_ = true;
		const auto before = std::ranges::find_if(shorts_, [&](const Short& other) {
			return SameCell(other.order, order_) && SameCell(other.at, world.player);
		});
		if (before == shorts_.end()) shorts_.push_back({order_, world.player, left});
		else if (left > before->left - settings.wanderSteps) {
			step.event = Event::Blocked;
			step.stall = Stall::Again;
			return step;
		} else before->left = left;
	}
	// One that went and now stands has nothing left to interrupt: no interval. Its next order is given from where it
	// stands, so a pinned character still gets no order at every update.
	const bool gone = settings.atOnce && standing && moved;
	const bool due = !ordered_ || gone || now < orderMs_ || now - orderMs_ >= settings.orderIntervalMs;
	const bool stands = gone || (standing && (now < orderMs_ || now - orderMs_ >= Interval(settings)));
	const bool obstructed = ordered_ && (std::exchange(renew_, false)
		|| (settings.layer == CollisionWorld::Layer::Movement && !Straight(world, world.player, order_, settings.layer)));
	const bool stalled = ordered_ && now >= anchorMs_ && now - anchorMs_ >= settings.stallMs;
	if (stalled) {
		if (++stalls_ >= settings.stallOrders) {
			step.event = Event::Blocked;
			step.stall = Stall::Still;
			return step;
		}
		anchorMs_ = now; // the next stall is counted from this order
		step.stall = Stall::Still;
	} else if (!lost && (!due || (!obstructed && !stands && ordered_ && Distance(world.player, order_) > settings.renew
		&& Distance(leg, order_) <= settings.renew))) {
		// Still on the way to an order that is still the right one.
		return step;
	}
	// Under way to the very cell it would be sent to: the same order again would only start the same walk anew.
	if (!lost && !stalled && !obstructed && !stands && ordered_ && leg.x == order_.x && leg.y == order_.y) return step;
	step.why = !ordered_ ? Why::First : stalled ? Why::Stall : lost ? Why::Lost : obstructed ? Why::InTheWay
		: stands ? Why::Stands : Why::Nearer;
	ordered_ = true;
	order_ = leg;
	orderMs_ = now;
	orderedAt_ = world.player;
	setOut_ = false;
	noted_ = false;
	step.event = Event::Order;
	step.order = leg;
	return step;
}
}
