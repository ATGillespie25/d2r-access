#include "look_due.h"
#include "test_support.h"

#include <vector>

// Whether a walk or a fight looks in an update: once something it goes by has changed, whatever the pace of updates.
using namespace D2RAccess::LookDue;
using D2RAccess::CollisionWorld::Position;

namespace {
constexpr uint64_t Start = 100'000;

Facts Walking(double x, uint64_t now) {
	return {.now = now, .player = Position{x, 50.5}, .able = Able::Moving, .living = 7, .thing = 3, .thingAt = Position{80.5, 50.5}};
}
// A watch that has just looked at `facts`, the thing gone for known since.
Watch Looked(const Facts& facts) {
	Watch watch;
	Check(watch.Due(facts), "what is begun is looked at in the first update");
	return watch;
}

void Changes() {
	const Facts before = Walking(20.2, Start);
	const auto next = [&](auto change) {
		Watch watch = Looked(before);
		Facts facts = before;
		facts.now += 7;
		change(facts);
		const bool due = watch.Due(facts);
		facts.now += 7;
		Check(!due || !watch.Due(facts), "and not again for the same change");
		return due;
	};
	Check(!next([](Facts&) {}), "nothing changed, nothing is looked at");
	Check(!next([](Facts& facts) { facts.player->x = 20.9; }), "nor for a step within a cell, by which nothing is decided");
	Check(next([](Facts& facts) { facts.player->x = 21.0; }), "the character on another cell");
	Check(next([](Facts& facts) { facts.able = Able::Standing; }), "come to stand");
	Check(next([](Facts& facts) { facts.able = Able::Busy; }), "in a blow");
	Check(next([](Facts& facts) { facts.living = 8; }), "an enemy more or less about");
	Check(next([](Facts& facts) { facts.thingAt->y = 49.9; }), "the enemy gone for on another cell");
	Check(next([](Facts& facts) { facts.thingAt.reset(); }), "or no longer there");
	Check(!next([](Facts& facts) { facts.thing = 4; facts.thingAt = Position{10, 10}; }), "what the last look itself chose is no change");
	Watch watch = Looked(before);
	Facts chosen = before;
	chosen.thing = 4;
	chosen.thingAt = Position{10, 10};
	Check(!watch.Due(chosen), "fixture: another one is gone for");
	chosen.thingAt = Position{11, 10};
	Check(watch.Due(chosen), "but its steps count from then on");
	watch.Ask();
	Check(watch.Due(chosen), "an order just given is looked at whatever was seen before");
}

void Orders() {
	Facts facts = Walking(20, Start);
	facts.able = Able::Standing;
	facts.orderFrom = Start + 250;
	Watch watch = Looked(facts);
	std::vector<uint64_t> looks;
	for (facts.now = Start + 10; facts.now < Start + 450; facts.now += 10) if (watch.Due(facts)) looks.push_back(facts.now - Start);
	Check(looks == std::vector<uint64_t>{RestMs, 250}, "one who stands is looked at the moment an order may be given again, once");
	facts.waits = true;
	facts.able = Able::Busy;
	Check(watch.Due(facts), "fixture: a blow begins");
	for (int update = 0; update < 5; ++update, facts.now += 7) Check(!watch.Due(facts), "an order that waits is not looked at while the character can't act");
	facts.able = Able::Standing;
	Check(watch.Due(facts), "but in the update it can");
}

// The same second of a run, at ten cells a second, on a slow and on a fast screen.
void Paces() {
	// The last update before the second is over may not have come to the tenth cell yet.
	for (const uint64_t step : {7, 16, 33, 140}) {
		Facts facts = Walking(20, Start);
		Watch watch = Looked(facts);
		int looks = 0;
		for (uint64_t after = step; after <= 1000; after += step) {
			facts.now = Start + after;
			facts.player->x = 20 + static_cast<double>(after) / 100;
			looks += watch.Due(facts);
		}
		Check(looks <= 11 && looks >= (step > 100 ? 7 : 9), "a walk is looked at once a cell and no oftener, however fast the updates");
		int still = 0;
		for (uint64_t after = 1000; after <= 3000; after += step) {
			facts.now = Start + after;
			still += watch.Due(facts);
		}
		Check(still >= 7 && still <= 11, "and one that covers no ground often enough to be found stuck");
	}
	Facts unread;
	unread.now = Start;
	Watch watch = Looked(unread);
	unread.now += RestMs;
	Check(watch.Due(unread), "with nothing to be read it looks all the same, so that this can be told");
}
}

int main() {
	Changes();
	Orders();
	Paces();
	Passed();
}
