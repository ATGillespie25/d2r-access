#include "inventory_moves.h"
#include "test_support.h"

using namespace D2RAccess::InventoryMoves;
using D2RAccess::InventoryArrivals::Place;

namespace {
const Item Scroll{2, 530, 2, Place::Backpack, 9, 3}, Ring{8, 520, 4, Place::Backpack, 0, 0}, Potion{9, 587, 2, Place::Belt, 1, 0};
constexpr uint64_t Look = 100, Pressed = 5000;

struct Bag {
	Watch watch;
	std::vector<Item> items{Scroll, Ring, Potion}, before = items;
	Seen seen{.gold = 100};
	uint32_t ground = 0, elsewhere = 0;
	uint64_t now = Pressed;
	std::vector<Result> Tick() {
		seen.before = &before;
		seen.items = &items;
		seen.grounded = [this](uint32_t id) { return id == ground; };
		seen.carried = [this](uint32_t id) { return id == elsewhere; };
		auto results = watch.Tick(seen, now);
		before = items;
		now += Look;
		return results;
	}
	void Lose(const Item& item) { std::erase_if(items, [&](const Item& other) { return other.id == item.id; }); }
	// The first look that ends something, within the time a press may go unanswered.
	std::vector<Result> Until(uint64_t ms = 3000) {
		for (const uint64_t end = now + ms; now < end;) if (auto results = Tick(); !results.empty()) return results;
		return {};
	}
};
bool Is(const std::vector<Result>& results, const Item& item, Outcome outcome, bool asked, int gold = 0, Ask ask = Ask::Move) {
	return results.size() == 1 && results[0].item.id == item.id && results[0].outcome == outcome && results[0].asked == (asked ? ask : Ask::Nothing) && results[0].gold == gold;
}

void Drops() {
	Bag bag;
	(void)bag.Tick();
	bag.watch.Asked(Scroll, bag.now);
	Check(bag.Tick().empty(), "an item that still lies in its cell is waited for");
	bag.Lose(Scroll);
	Check(bag.Tick().empty() && bag.watch.Asks(Scroll.id), "one that left it is not said to be anywhere yet");
	bag.ground = Scroll.id;
	Check(Is(bag.Tick(), Scroll, Outcome::Dropped, true) && !bag.watch.Busy(), "once it lies on the ground it was dropped");
	Check(bag.Until().empty(), "said once");
	bag.Lose(Ring);
	bag.ground = Ring.id;
	Check(Is(bag.Tick(), Ring, Outcome::Dropped, false), "one the mouse or a pad dropped is told too");
}

void Sales() {
	Bag bag;
	bag.seen.shop = true;
	(void)bag.Tick();
	bag.watch.Asked(Scroll, bag.now);
	bag.Lose(Scroll);
	Check(bag.Tick().empty(), "gone, but not paid for yet");
	bag.seen.gold = 101;
	Check(Is(bag.Tick(), Scroll, Outcome::Sold, true, 1), "gone while the gold rose: sold for the difference");
	bag.seen.gold = 130;
	Check(bag.Tick().empty(), "gold paid before the item is seen to go");
	bag.Lose(Ring);
	Check(Is(bag.Tick(), Ring, Outcome::Sold, false, 29), "is what it brought");

	Bag two;
	two.seen.shop = true;
	(void)two.Tick();
	two.Lose(Scroll);
	two.Lose(Ring);
	two.seen.gold = 150;
	const auto both = two.Tick();
	Check(both.size() == 2 && both[0].outcome == Outcome::Sold && both[1].outcome == Outcome::Sold && !both[0].gold && !both[1].gold,
		"two sold in one look are sold, for no sum that would be a guess");
}

void NoClaimWithoutASign() {
	Bag bag;
	(void)bag.Tick();
	bag.watch.Asked(Scroll, bag.now);
	bag.Lose(Scroll);
	bag.seen.gold = 200;
	(void)bag.Tick();
	Check(bag.watch.Busy(), "gold that rises with no shop open is no sale");
	Check(Is(bag.Until(), Scroll, Outcome::Gone, true), "what is seen nowhere is only gone");

	Bag shop;
	shop.seen.shop = true;
	(void)shop.Tick();
	shop.seen.gold = 150;
	(void)shop.Tick();
	for (uint64_t at = 0; at <= Watch::PaidMs; at += Look) (void)shop.Tick();
	shop.Lose(Potion);
	Check(shop.Tick().empty() && Is(shop.Until(), Potion, Outcome::Gone, false), "gold from before does not pay for a potion drunk now");
	shop.seen.gold = 120;
	shop.Lose(Ring);
	Check(shop.Tick().empty(), "gold spent is no sale");
}

void Refusals() {
	Bag bag;
	(void)bag.Tick();
	const uint64_t at = bag.now;
	bag.watch.Asked(Ring, at);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true) && bag.now - Look == at + Watch::RefusedMs, "one that never moved was refused, a second after the press");
	Check(bag.Until().empty(), "said once");
	bag.watch.Asked(Ring, bag.now);
	bag.watch.Asked(Ring, bag.now + Look);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true) && !bag.watch.Busy(), "two presses on one thing have one answer");
}

void OthersSayIt() {
	Bag bag;
	(void)bag.Tick();
	bag.watch.Asked(Scroll, bag.now);
	bag.Lose(Scroll);
	bag.seen.held = Scroll.id;
	Check(Is(bag.Tick(), Scroll, Outcome::Quiet, true), "a short press takes it in hand, which is said there");
	bag.seen.held = 0;
	bag.watch.Asked(Ring, bag.now);
	bag.items[0].place = Place::PersonalStash;
	Check(Is(bag.Tick(), Ring, Outcome::Quiet, true), "sent into the stash it has that notice");
	bag.watch.Asked(Potion, bag.now);
	bag.Lose(Potion);
	bag.elsewhere = Potion.id;
	Check(Is(bag.Tick(), Potion, Outcome::Quiet, true), "one in a place that isn't looked at is still the player's");
	bag.watch.Asked(bag.items[0], bag.now);
	bag.watch.Forget(Ring.id);
	Check(!bag.watch.Busy() && bag.Until().empty(), "and one another notice has taken is dropped");
}

// D on a potion, 2026-12-30: only the next item's name was said, 1.7 s before the watch gave the potion up.
void Uses() {
	Bag bag;
	(void)bag.Tick();
	bag.watch.Asked(Potion, bag.now, Ask::Use);
	Check(bag.watch.Asks() && bag.Tick().empty(), "a potion still there is waited for");
	bag.Lose(Potion);
	Check(Is(bag.Tick(), Potion, Outcome::Used, true, 0, Ask::Use) && !bag.watch.Asks(), "gone at the right click's asking, it was used, at once");
	bag.watch.Asked(Ring, bag.now, Ask::Use);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true, 0, Ask::Use), "what no right click uses is still there");
	bag.watch.Asked(Scroll, bag.now, Ask::Use);
	bag.Lose(Scroll);
	bag.ground = Scroll.id;
	Check(Is(bag.Tick(), Scroll, Outcome::Dropped, true, 0, Ask::Use), "what lies on the ground was not used");
}

void HeldKey() {
	Bag bag;
	(void)bag.Tick();
	bag.watch.Asked(Ring, bag.now);
	const uint64_t up = bag.now + 3 * Watch::RefusedMs;
	while (bag.now < up) {
		bag.watch.Held(bag.now);
		Check(bag.Tick().empty(), "while the key is down the click is not over, and nothing is refused");
	}
	Check(Is(bag.Until(), Ring, Outcome::Refused, true) && bag.now - Look >= up - Look + Watch::RefusedMs, "the wait is from the key's end");
}
}

int main() {
	Uses();
	HeldKey();
	Drops();
	Sales();
	NoClaimWithoutASign();
	Refusals();
	OthersSayIt();
	Passed();
}
