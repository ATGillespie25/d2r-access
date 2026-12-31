#include "act_outcome.h"
#include "cast_sign.h"
#include "ground_item_layout.h"
#include "test_support.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess::ActOutcome;
using D2RAccess::EntityModel::Category;
using D2RAccess::EntityModel::Entity;
using Thing = D2RAccess::EntityModel::Kind;

namespace {
constexpr uint64_t Step = 50, Ordered = 10'000;

// Looks every Step from the order on; `at` sets what the look so many milliseconds after it shows.
// Every answer given up to `until`, with when.
using Given = std::vector<std::pair<Answer, uint64_t>>;
Given Run(Kind kind, uint64_t until, const std::function<void(Sight&, uint64_t)>& at) {
	Watch watch;
	watch.Start(kind, Ordered);
	Given given;
	for (uint64_t after = Step; after <= until; after += Step) {
		Sight sight{.now = Ordered + after, .body = Body::Standing, .there = true};
		at(sight, after);
		if (const Answer answer = watch.Tick(sight); answer != Answer::Waiting) given.emplace_back(answer, after);
	}
	return given;
}
bool Only(const Given& given, Answer answer) { return given.size() == 1 && given[0].first == answer; }
void Nothing(Sight&, uint64_t) {}

Entity Of(Thing kind, Category category = Category::Unknown, uint8_t unit = 2) {
	Entity entity;
	entity.kind = kind;
	entity.category = category;
	entity.unit = unit;
	return entity;
}

void Kinds() {
	Check(KindOf(Of(Thing::Item, Category::Item)) == Kind::Item, "an item");
	Check(KindOf(Of(Thing::Enemy, Category::Enemy, 1)) == Kind::Strike, "an enemy is struck");
	Check(KindOf(Of(Thing::Npc, Category::Npc, 1)) == Kind::Opens && KindOf(Of(Thing::Object, Category::Stash)) == Kind::Opens, "a conversation and the stash open");
	Check(KindOf(Of(Thing::Exit, Category::Exit, 5)) == Kind::Way && KindOf(Of(Thing::Exit, Category::Exit, Entity::NoUnit)) == Kind::Border,
		"stairs are taken, an area border is walked across");
	Check(KindOf(Of(Thing::Exit, Category::Waypoint)) == Kind::NoSign, "a waypoint may only light up");
	Check(KindOf(Of(Thing::Corpse, Category::Corpse, 0)) == Kind::Corpse, "a corpse");
	auto pad = Of(Thing::Object);
	pad.padClass = 192;
	Check(KindOf(pad) == Kind::Pad, "a teleport pad");
	auto chest = Of(Thing::Object), door = chest, seal = chest, well = Of(Thing::Object, Category::Shrine);
	chest.container = true;
	door.shutDoor = static_cast<D2RAccess::Generated::DoorSound>(1);
	seal.seal = 1;
	Check(KindOf(chest) == Kind::Object && KindOf(door) == Kind::Object && KindOf(seal) == Kind::Object && KindOf(well) == Kind::Object,
		"a chest, a door, a seal and a shrine change when used");
	well.well = true;
	Check(KindOf(well) == Kind::NoSign && KindOf(Of(Thing::Object)) == Kind::NoSign, "a well and what is not known need not");
}

void Succeeds() {
	const auto when = [](uint64_t at, auto set) { return [at, set](Sight& sight, uint64_t after) { if (after >= at) set(sight); }; };
	Check(Only(Run(Kind::Object, 5000, when(300, [](Sight& s) { s.there = false; })), Answer::Used), "a chest offered no more was used, said once");
	Check(Only(Run(Kind::Object, 5000, when(300, [](Sight& s) { s.changed = true; })), Answer::Used), "a door that stands open was used");
	Check(Only(Run(Kind::Item, 5000, when(300, [](Sight& s) { s.there = false; s.ours = true; })), Answer::PickedUp), "an item of the player's now was picked up");
	Check(Only(Run(Kind::Item, 5000, [](Sight& s, uint64_t after) { if (after >= 900) s.there = false; if (after >= 1100) s.ours = true; }), Answer::PickedUp),
		"it may reach the player a moment after it leaves the ground, past the time of a refusal too");
	Check(Only(Run(Kind::Item, 5000, [](Sight& s, uint64_t after) { if (after >= 300) { s.there = false; s.ours = after >= 1100; } }), Answer::PickedUp),
		"a guest's own item may take most of a second to reach them, and is not called gone meanwhile");
	Check(Only(Run(Kind::Corpse, 5000, when(300, [](Sight& s) { s.there = false; })), Answer::PickedUp), "a corpse gone is taken");
	Check(Only(Run(Kind::Opens, 5000, when(300, [](Sight& s) { s.panel = true; })), Answer::Quiet), "a panel is read by its own reader");
	Check(Only(Run(Kind::Way, 5000, when(2500, [](Sight& s) { s.level = true; })), Answer::Quiet), "a level is named by its own reader, and may take a while");
	Check(Only(Run(Kind::Way, 5000, when(300, [](Sight& s) { s.changed = true; })), Answer::Used), "stairs that only fold open were used");
	Check(Only(Run(Kind::Border, 5000, when(300, [](Sight& s) { s.level = true; })), Answer::Quiet), "a border crossed");
	Check(Only(Run(Kind::Pad, 5000, when(600, [](Sight& s) { s.jumped = true; })), Answer::Quiet), "a pad's jump has its own word");
	Check(Only(Run(Kind::Strike, 5000, [](Sight& s, uint64_t after) { if (after == 300) s.body = Body::Acting; }), Answer::Quiet), "a blow begun is heard");
	Check(Only(Run(Kind::Strike, 5000, [](Sight& s, uint64_t after) { if (after == 300) s.body = Body::Hit; }), Answer::Refused), "a blow taken is none given");
	Check(Only(Run(Kind::Strike, 5000, when(300, [](Sight& s) { s.dead = true; })), Answer::Quiet), "an enemy that died before it is no refusal");
	Check(Only(Run(Kind::Strike, 5000, when(300, [](Sight& s) { s.struck = true; })), Answer::Quiet), "nor is a blow the character shows nothing of, when another sign does");
}

// A slow bolt, 2026-12-27: the game never showed the cast, and the enemy died only when the bolt was there.
void SlowMissile() {
	namespace Mode = D2RAccess::GroundItemLayout;
	constexpr uint64_t Hits = 1800;
	const auto cast = [](std::optional<int> before, std::optional<int> after) {
		return Run(Kind::Strike, 5000, [=](Sight& s, uint64_t at) {
			s.struck = D2RAccess::CastSign::Taken({before, Mode::Neutral}, {after, Mode::Neutral});
			s.counted = before && after;
			s.dead = at >= Hits;
		});
	};
	Check(Only(cast(7, 8), Answer::Quiet), "a bolt still in the air is no refusal: the game counted the order");
	const auto refused = cast(7, 7);
	Check(!refused.empty() && refused[0].first == Answer::Refused, "one the game did not count is");
	Check(Only(cast(std::nullopt, std::nullopt), Answer::Quiet), "and with the count unread nothing false is said");
}

void TimesOut() {
	for (const auto& [kind, limit] : {std::pair{Kind::Item, RefusedMs}, std::pair{Kind::Object, RefusedMs}, std::pair{Kind::Opens, RefusedMs},
			std::pair{Kind::Corpse, RefusedMs}, std::pair{Kind::Strike, RefusedMs}, std::pair{Kind::Way, WayMs}, std::pair{Kind::Pad, PadMs}}) {
		const auto given = Run(kind, 9000, Nothing);
		Check(Only(given, Answer::Refused) && given[0].second == limit, "no sign in time is refused, once: kind " + std::to_string(static_cast<int>(kind)));
	}
	Check(Only(Run(Kind::Border, 9000, Nothing), Answer::Blocked), "a border not got across is blocked");
	const auto walking = Run(Kind::Object, 9000, [](Sight& s, uint64_t after) { if (after <= 2000) s.body = Body::Moving; });
	Check(Only(walking, Answer::Refused) && walking[0].second == 2000 + RefusedMs, "the walk up to it does not count");
	const auto forever = Run(Kind::Object, 9000, [](Sight& s, uint64_t) { s.body = Body::Moving; });
	Check(Only(forever, Answer::Refused) && forever[0].second == LongestMs, "but does not go on for ever");
	const auto late = Run(Kind::Object, 9000, [](Sight& s, uint64_t after) { if (after >= 2000) s.there = false; });
	Check(late.size() == 2 && late[0].first == Answer::Refused && late[1].first == Answer::Used, "a slow connection's answer mends it");
	const auto pad = [](uint64_t at) { return Run(Kind::Pad, 9000, [at](Sight& s, uint64_t after) { s.jumped = after >= at; }); };
	const auto slow = pad(PadJumpMs - Step);
	Check(slow.size() == 2 && slow[0].first == Answer::Refused && slow[1].first == Answer::Quiet, "so does a slow pad's jump, as long as one is looked for");
	Check(Only(pad(PadJumpMs + Step), Answer::Refused), "and no longer");
	Check(Only(Run(Kind::Object, 9000, [](Sight& s, uint64_t after) { if (after >= RefusedMs + LateMs + Step) s.there = false; }), Answer::Refused),
		"much later it is another's doing");
	Check(Only(Run(Kind::Item, 9000, [](Sight& s, uint64_t after) { if (after >= 2000) s.there = false; }), Answer::Refused), "and an item another took is not said twice");
}

void Gone() {
	const auto taken = Run(Kind::Item, 5000, [](Sight& s, uint64_t after) { if (after >= 300) { s.there = false; s.ours = false; } });
	Check(Only(taken, Answer::Gone) && taken[0].second == 300 + OwnMs, "an item another player took is gone, never refused");
	Check(Only(Run(Kind::Item, 5000, [](Sight& s, uint64_t after) { if (after >= 900) s.there = false; }), Answer::Gone),
		"one that goes as the time runs out is waited for, and gone");
}

// One look can miss what is there: a room or a unit that could not be read leaves the rest of the ground.
void Misses() {
	const auto miss = [](uint64_t from, uint64_t to) { return [=](Sight& s, uint64_t after) { s.alone = true; if (after >= from && after < to) s.there = false; }; };
	const auto once = Run(Kind::Item, 9000, miss(300, 300 + Step));
	Check(Only(once, Answer::Refused) && once[0].second == RefusedMs, "missed by one look and seen again, an item is still there, and refused in its time");
	const auto twice = Run(Kind::Item, 9000, miss(300, 9000));
	Check(Only(twice, Answer::PickedUp) && twice[0].second == 300 + OwnMs, "off the ground for good, alone in the game, and it was picked up");
	for (const Kind kind : {Kind::Object, Kind::Corpse}) Check(Only(Run(kind, 9000, miss(300, 300 + Step)), Answer::Refused), "nor is a chest or a corpse used for one look without it");
	const auto kept = Run(Kind::Item, 9000, [](Sight& s, uint64_t after) {
		s.alone = true;
		s.fresh = after % (4 * Step) == 0;
		if (after >= 400 && after < 600) s.there = false;
	});
	Check(Only(kept, Answer::Refused), "a look kept from before is no second one");
	const auto again = Run(Kind::Item, 9000, [](Sight& s, uint64_t after) { if (after == 300 || after >= 800) s.there = false; });
	Check(Only(again, Answer::Gone) && again[0].second == 800 + OwnMs, "its time to turn up counts from when it really went");
	const auto lost = Run(Kind::Item, 9000, [](Sight& s, uint64_t after) { if (after == 300) s.there = false; else if (after > 300) s.there.reset(); });
	Check(Only(lost, Answer::Reached) && lost[0].second == LongestMs, "missed once and never read again, it is answered all the same");
	const auto last = Run(Kind::Item, 9000, [](Sight& s, uint64_t after) { s.body = Body::Moving; if (after >= LongestMs - Step) s.there = false; });
	Check(Only(last, Answer::Gone) && last[0].second == LongestMs - Step + OwnMs, "one that goes at the very end still has its time");
}

// Every update looks, on whatever screen: gone is what two of them miss, GoneMs apart.
void AtAnyPace() {
	for (const uint64_t step : {7, 16, 33, 140}) {
		Watch watch;
		watch.Start(Kind::Corpse, Ordered);
		uint64_t gone = 0;
		for (uint64_t after = 0; !gone; after += step)
			if (watch.Tick({.now = Ordered + after, .body = Body::Standing, .there = after < 200}) == Answer::PickedUp) gone = after;
		Check(gone >= 200 + GoneMs && gone <= 200 + std::max(GoneMs, step) + 2 * step, "a corpse gone is told once it was missed for long enough, by two looks at least");
		watch.Start(Kind::Corpse, Ordered);
		for (uint64_t after = 0; after < 500; after += step)
			Check(watch.Tick({.now = Ordered + after, .body = Body::Standing, .there = after / step != 3}) == Answer::Waiting, "and one look that misses it is none");
	}
}

// 2026-12-30, the bag full: the game takes the item up and throws it down again, and it lies there after 0.65 s.
void NoRoom() {
	const auto thrown = [](uint64_t from, bool alone) {
		return Run(Kind::Item, 9000, [=](Sight& s, uint64_t after) {
			s.alone = alone;
			s.ours = false;
			if (after < 50 || after >= 700) return;
			s.there = false;
			s.falls = after >= from;
		});
	};
	for (const bool alone : {true, false}) {
		const auto at_once = thrown(50, alone);
		Check(Only(at_once, Answer::Refused) && at_once[0].second == 50, "an item on its way back down was refused, and never picked up");
		Check(Only(thrown(150, alone), Answer::Refused), "nor when it is a look or two before it is seen to fall");
		Check(Only(thrown(9000, alone), Answer::Refused), "nor when its fall can't be seen: it lies there again");
	}
	const auto later = Run(Kind::Item, 9000, [](Sight& s, uint64_t after) {
		s.falls = after < 700;
		s.there = after >= 700 && after < 1500;
		s.ours = after >= 1500;
	});
	Check(later.size() == 2 && later[0].first == Answer::Refused && later[1].first == Answer::PickedUp, "one that is the player's after all is still told");
}

void Unread() {
	const auto blind = [](Sight& s, uint64_t) { s.there.reset(); s.body = Body::Unknown; };
	Check(Only(Run(Kind::NoSign, 5000, Nothing), Answer::Reached), "of a thing that gives no sign only the arrival is said");
	Check(Only(Run(Kind::NoSign, 5000, [](Sight& s, uint64_t after) { if (after >= 300) s.changed = true; }), Answer::Used), "though it may give one");
	Check(Only(Run(Kind::NoSign, 5000, [](Sight& s, uint64_t after) { if (after >= 300) s.panel = true; }), Answer::Quiet), "or open its panel");
	for (const Kind kind : {Kind::Item, Kind::Object, Kind::Corpse}) Check(Only(Run(kind, 9000, blind), Answer::Reached), "what cannot be read is never refused");
	Check(Only(Run(Kind::Strike, 9000, blind), Answer::Quiet), "nor a blow, of which nothing is said");
}

// What the next press goes to, and whether a way out may be used again.
void After() {
	Check(!DoneWith(Kind::Way, Answer::Used) && DoneWith(Kind::Way, Answer::Quiet), "stairs that folded open are still to be taken, a level reached is done with");
	Check(DoneWith(Kind::Object, Answer::Used) && DoneWith(Kind::Item, Answer::PickedUp) && DoneWith(Kind::Item, Answer::Gone), "what was used, taken or lost is done with");
	Check(!DoneWith(Kind::Strike, Answer::Quiet), "an enemy struck at is not");
	for (const Kind kind : {Kind::Way, Kind::Object, Kind::Item}) Check(!DoneWith(kind, Answer::Refused), "what refused may be tried again");
	Check(FreesWay(Kind::Way, Answer::Used), "folded open, a way out is free again");
	Check(!FreesWay(Kind::Way, Answer::Refused) && WayMs >= D2RAccess::WarpGuard::WaitMs, "refused, it is freed by the guard's own time, which is over by then");
	Check(!FreesWay(Kind::Way, Answer::Quiet) && !FreesWay(Kind::Way, Answer::TookOver) && !FreesWay(Kind::Object, Answer::Used),
		"taken, or not known, it is not, and a chest says nothing of it");
}

// Telekinesis at a thing: its sign as for a use, and without one the cast's own.
void Casts() {
	for (const Answer answer : {Answer::Used, Answer::PickedUp, Answer::Gone, Answer::Refused, Answer::Quiet, Answer::TookOver})
		Check(OfCast(answer, false, true) == answer && OfCast(answer, true, true) == answer, "what the thing shows stands");
	Check(OfCast(Answer::Reached, true, true) == Answer::Quiet, "a lever says nothing, and nobody arrived at it: the cast was heard");
	Check(OfCast(Answer::Reached, false, true) == Answer::Refused, "a cast the game did not take is refused");
	Check(OfCast(Answer::Reached, false, false) == Answer::Quiet, "unless that could not be read");
}

// A Teleport: heard when it lands, so only one that moved nobody is told.
void Hops() {
	const auto hop = [](const std::function<void(Sight&, uint64_t)>& at) {
		return Run(Kind::Hop, 9000, [&](Sight& s, uint64_t after) { s.there.reset(); s.moved = false; at(s, after); });
	};
	const auto moved = hop([](Sight& s, uint64_t after) { s.moved = after >= 300; });
	Check(Only(moved, Answer::Quiet) && moved[0].second == 300, "a hop that moved the player says nothing, and is over at once");
	const auto still = hop(Nothing);
	Check(Only(still, Answer::Refused) && still[0].second == TeleportSettleMs, "one that did not is told, once");
	const auto taken = hop([](Sight& s, uint64_t after) { s.struck = after >= 100; s.counted = true; s.body = after < 500 ? Body::Acting : Body::Standing; });
	Check(Only(taken, Answer::Refused) && taken[0].second == TeleportSettleMs, "that the game took the order makes no difference");
	const auto uncounted = hop([](Sight& s, uint64_t) { s.counted = false; });
	Check(Only(uncounted, Answer::Refused), "nor that its count can't be read");
	Check(Only(hop([](Sight& s, uint64_t after) { s.level = after >= 300; }), Answer::Quiet), "in another level meanwhile, nothing is said");
	Check(Only(hop([](Sight& s, uint64_t after) { if (after >= 300) s.body = Body::Down; }), Answer::TookOver), "nor to a player who died");
	Check(Only(hop([](Sight& s, uint64_t after) { s.panel = after >= 300; }), Answer::TookOver), "nor over a menu they opened");
	const auto walking = hop([](Sight& s, uint64_t) { s.body = Body::Moving; });
	Check(Only(walking, Answer::Refused) && walking[0].second == TeleportSettleMs, "running at a wall meanwhile does not put it off");
	Check(Only(hop([](Sight& s, uint64_t after) { s.moved = after > TeleportSettleMs; }), Answer::Refused), "a walk after it was told mends nothing");
	Check(Only(hop([](Sight& s, uint64_t) { s.moved.reset(); }), Answer::Quiet), "where the player can't be read, nothing false is said");
	Check(!DoneWith(Kind::Hop, Answer::Quiet), "and no target is done with by it");
}

void Ends() {
	Watch watch;
	const auto look = [&](uint64_t after, bool there = true) { return watch.Tick({.now = Ordered + after, .body = Body::Standing, .there = there}); };
	Check(!watch.Active() && look(100) == Answer::Waiting, "nothing ordered, nothing answered");
	watch.Start(Kind::Object, Ordered);
	Check(watch.Owes() && look(900) == Answer::Waiting, "an answer is owed");
	watch.Start(Kind::Item, Ordered + 900);
	Check(look(1100) == Answer::Waiting && watch.What() == Kind::Item, "another order has its own time, and the first is not refused");
	Check(look(1900) == Answer::Refused && watch.Active() && !watch.Owes(), "refused, it is owed no more");
	watch.Start(Kind::Object, Ordered);
	(void)look(500);
	watch.Cancel();
	Check(!watch.Active() && look(3000) == Answer::Waiting && look(3100, false) == Answer::Waiting, "stopped, nothing more is said of it");
	Check(Only(Run(Kind::Object, 5000, [](Sight& s, uint64_t after) { if (after == 300) s.body = Body::Down; }), Answer::TookOver), "a death is no refusal");
	Check(Only(Run(Kind::Strike, 5000, [](Sight& s, uint64_t after) { if (after >= 300) s.panel = true; }), Answer::TookOver), "nor is the menu the player opened");
	Check(Only(Run(Kind::Item, 5000, [](Sight& s, uint64_t after) { if (after >= 300) s.level = true; }), Answer::TookOver), "nor another level");
}
}

int main() {
	Kinds();
	Succeeds();
	SlowMissile();
	TimesOut();
	Gone();
	Misses();
	AtAnyPace();
	NoRoom();
	Unread();
	After();
	Casts();
	Hops();
	Ends();
	Passed();
}
