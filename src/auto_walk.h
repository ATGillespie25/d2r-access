#pragma once

#include "collision_world.h"

#include <cstdint>
#include <vector>

// Walking a proved route by giving the game one destination at a time. The
// game's own movement only finds its way over short, plain ground, so each
// order is the farthest point of the route the body can reach in a straight
// line, and the next is given as that one is neared. Pure logic over the
// collision World, unit-tested without the game; what carries the order to the
// game is the caller's business.
namespace D2RAccess::AutoWalk {
using CollisionWorld::Position;

// Navigation policy, not game constants. A GUESS each, never measured. Distances are collision subtiles.
struct Settings {
	CollisionWorld::Layer layer = CollisionWorld::Layer::Terrain; // S and a retreat test live blockers as well as terrain
	double reach = 20;  // the farthest an order is given from the player
	double renew = 6;   // a new order once the player is this near the last one
	uint64_t orderIntervalMs = 250; // to a character on its way, orders are given no faster than this
	// GUESS: nor is one given again this soon to a character that hasn't moved since it: a guest's may still be on its way, and
	// nothing tells it from one the game dropped.
	uint64_t unstartedMs = 400;
	// No ground covered for this long after an order is a stall; the order is
	// given again, and after `stallOrders` of them in a row the walk is blocked: 2 seconds in all, as long as a player
	// is to wait for word of a walk that goes nowhere. The order given again is what has the markers beside the
	// character looked for (WalkOrders::StuckMs), so it comes no sooner than that.
	double stallDistance = 1;
	uint64_t stallMs = 1000;
	int stallOrders = 2;
	// Moving round and round resets that count, so two more end the walk blocked
	// (docs/keyboard-play.md, barricades):
	// the player within `wanderRadius` of one spot for `wanderMs`, and no nearer; or the walk's
	// remaining steps not `headwaySteps` fewer for `headwayMs`, counted again when
	// the route grows by `regrowSteps` (a wall newly seen). Zero ms turns one off.
	double wanderRadius = 3;
	uint64_t wanderMs = 2500;
	double wanderSteps = 2; // nearer by this many steps of the path it is slow, and does not wander
	double headwaySteps = 5;
	uint64_t headwayMs = 8000;
	double regrowSteps = 25;
	// A loop is known by its coming round: the same order ending short on the same cell a second time, the way left no
	// shorter by `wanderSteps`, is blocked. The lap covers ground, so no stall sees it. Off for S, which has its own refusals.
	bool againBlocks = true;
	// A character that went and now stands is ordered at once, with no interval. Off for S, which keeps to the interval.
	bool atOnce = true;
};

// Whether the body walks from one cell to the other in a straight line.
bool Straight(const CollisionWorld::World& world, Position from, Position to, CollisionWorld::Layer layer = CollisionWorld::Layer::Terrain);
// The farthest point of `path` within reach that the body walks straight to
// from the player; the first cell when not even that one is, so a walk always
// has somewhere to start. `path` must not be empty.
Position Leg(const CollisionWorld::World& world, const std::vector<Position>& path, const Settings& settings);

enum class Event { None, Order, Blocked };
enum class Stall { None, Still, Wander, Headway, Again }; // which check found a walk blocked, or had its order given again
enum class Why { First, Nearer, Stands, Stall, Lost, InTheWay }; // why an order is given, for the test log
struct Step {
	Event event = Event::None;
	Position order; // where to send the character, with Event::Order
	Stall stall = Stall::None;
	Why why = Why::Nearer;
};

class Walker {
public:
	void Start();
	void Stop() { *this = {}; }
	bool Active() const { return active_; }
	// `path` is the route from the player's cell as it is now, proved again by
	// the caller as often as it likes; an empty one gives no order. `remaining`
	// is the whole walk's length in steps when `path` is only its first leg.
	// `standing`: the character is seen to stand, free to act, so the last order was dropped or is carried
	// out: the next is given at once if it has moved since that order, after `unstartedMs` if not, and not only after a stall.
	Step Tick(const CollisionWorld::World& world, const std::vector<Position>& path, uint64_t now, const Settings& settings,
		double remaining = -1, bool standing = false);
	// The character cannot act now, in the middle of a blow say, when the game drops an order. That time
	// counts for no stall, and the next Tick orders at once. Called for as long as it lasts, in place of Tick.
	void Lose(uint64_t now);
	// Somebody has come to stand on the way to the last order: the next Tick may give another at once.
	void Renew() { renew_ = true; }
	bool Ordered() const { return ordered_; }
	// From when on an order may be due with nothing changed; 0 before the first. One that went and stands is due already,
	// and the look that sees it stand gives the order.
	uint64_t OrderFrom(const Settings& settings) const { return ordered_ ? orderMs_ + Interval(settings) : 0; }
	Position LastOrder() const { return order_; }
private:
	bool active_ = false, ordered_ = false, renew_ = false;
	Position order_{}, anchor_{}; // the last order; where the player stood when last seen moving
	uint64_t orderMs_ = 0, anchorMs_ = 0;
	Position orderedAt_;  // where the character stood at the last order
	bool setOut_ = false; // and whether it has moved since
	uint64_t Interval(const Settings& settings) const { return setOut_ ? settings.orderIntervalMs : settings.unstartedMs; }
	uint64_t lostMs_ = 0; // since when the character could not act; 0 while it can
	int stalls_ = 0;
	// Where orders of this walk ended short, and what was left then; `noted_`: the last order's end is in already.
	struct Short { Position order, at; double left; };
	std::vector<Short> shorts_;
	bool noted_ = false;
	Position wanderFrom_{}; // the spot the player has not left by `wanderRadius` since `wanderMs_`
	double wanderLeft_ = 0; // what was left to walk then
	uint64_t wanderMs_ = 0, headwayMs_ = 0;
	double headwayFrom_ = 0; // the remaining steps headway is counted from, since `headwayMs_`
};
}
