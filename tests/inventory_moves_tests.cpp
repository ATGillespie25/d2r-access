#include "inventory_moves.h"
#include "slow_game.h"
#include "test_support.h"

using namespace D2RAccess::InventoryMoves;
using D2RAccess::InventoryArrivals::Place;

namespace {
const Item Scroll{2, 530, 2, Place::Backpack, 9, 3}, Ring{8, 520, 4, Place::Backpack, 0, 0}, Potion{9, 587, 2, Place::Belt, 1, 0};
constexpr uint64_t Look = 100;

struct Bag {
	Watch watch;
	std::vector<Item> items{Scroll, Ring, Potion}, before = items;
	Seen seen{.gold = 100};
	uint32_t ground = 0, elsewhere = 0;
	SlowGame game{.frameMs = Look};
	bool down = false;
	uint64_t now = game.ms;
	// One update, in which all is looked through if a sample is due or something has its answer, as the service does it.
	std::vector<Result> Tick() {
		const auto clock = game.Next();
		now = clock.ms;
		seen.before = &before;
		seen.items = &items;
		seen.grounded = [this](uint32_t id) { return id == ground; };
		seen.carried = [this](uint32_t id) { return id == elsewhere; };
		const bool answered = watch.Asks() && watch.Look(seen, down, clock);
		if (!answered && game.frameMs < Look) return {};
		auto results = watch.Tick(seen, now);
		before = items;
		return results;
	}
	void Lose(const Item& item) { std::erase_if(items, [&](const Item& other) { return other.id == item.id; }); }
	// The first look that ends something, within the time a press may go unanswered.
	std::vector<Result> Until(uint64_t ms = 3000) {
		for (const uint64_t end = game.ms + ms; game.ms < end;) if (auto results = Tick(); !results.empty()) return results;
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
	Check(bag.Tick().empty() && bag.watch.AskedOf(Scroll.id) == Ask::Move, "one that left it is not said to be anywhere yet");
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
	bag.game.frameMs = 16;
	uint64_t at = bag.game.ms;
	bag.watch.Asked(Potion, at, Ask::Use);
	Check(Is(bag.Until(), Potion, Outcome::Refused, true, 0, Ask::Use) && bag.game.ms - at <= 130, "a potion that never went was refused, a turn of the game and a few updates after the press");
	at = bag.game.ms;
	bag.watch.Asked(Ring, at);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true) && bag.game.ms - at >= Watch::GuestMs, "what was to be sold, dropped or moved has a second, on a host too");
	Check(bag.Until().empty() && !bag.watch.Asks() && !bag.watch.Busy(), "said once, and nothing is owed any more");
	bag.watch.Asked(Ring, bag.now);
	(void)bag.Tick();
	bag.watch.Asked(Ring, bag.now);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true) && !bag.watch.Busy() && bag.Until().empty(), "two presses on one thing have one answer");

	bag.game.host = false;
	at = bag.game.ms;
	bag.watch.Asked(Potion, at, Ask::Use);
	Check(Is(bag.Until(), Potion, Outcome::Refused, true, 0, Ask::Use) && bag.game.ms - at >= Watch::GuestMs, "a guest sees no turns, and waits a second");
	at = bag.game.ms;
	bag.watch.Asked(Ring, at, Ask::Use, Kind::Useless);
	Check(Is(bag.Until(), Ring, Outcome::Refused, true, 0, Ask::Use) && bag.game.ms - at <= 100, "but not for what no right click uses");
	bag.game.host = true;
	at = bag.game.ms;
	bag.watch.Asked(Scroll, at, Ask::Use, Kind::Stays);
	Check(Is(bag.Until(), Scroll, Outcome::Refused, true, 0, Ask::Use) && bag.game.ms - at >= Watch::GuestMs, "what may work and stay has a second on a host too");
}

void SlowServer() {
	Bag bag;
	(void)bag.Tick();
	bag.game.frameMs = 16;
	bag.game.turnMs = 1500;
	bag.watch.Asked(Potion, bag.now, Ask::Use);
	for (const uint64_t from = bag.game.ms; bag.game.ms - from < 1400;) Check(bag.Tick().empty(), "a server that hangs has refused nothing");
	bag.Lose(Potion);
	Check(Is(bag.Tick(), Potion, Outcome::Used, true, 0, Ask::Use), "and its answer is told in the update it shows in");
}

// A guest's host may take longer than we wait.
void LateAnswer() {
	Bag bag;
	bag.game.host = false;
	(void)bag.Tick();
	bag.watch.Asked(Potion, bag.now, Ask::Use);
	bag.watch.Asked(Ring, bag.now);
	const auto both = bag.Until();
	Check(both.size() == 2 && both[0].outcome == Outcome::Refused && both[1].outcome == Outcome::Refused, "two asked for one after the other are both refused");
	bag.watch.Asked(Scroll, bag.now); // another key meanwhile
	(void)bag.Tick();
	bag.Lose(Potion);
	Check(Is(bag.Tick(), Potion, Outcome::Used, true, 0, Ask::Use), "a potion drunk after its refusal is still told, with another key pressed in between");
	bag.items[1].place = Place::Worn;
	Check(bag.watch.AskedOf(Ring.id) == Ask::Move && Is(bag.Tick(), Ring, Outcome::Quiet, true), "and one put on late is told as what was asked for");
	bag.items[1].place = Place::Backpack;
	(void)bag.Until();
	Check(bag.watch.AskedOf(Ring.id) == Ask::Nothing, "once");

	bag.items.push_back(Potion);
	(void)bag.Tick();
	bag.watch.Asked(Potion, bag.now, Ask::Use);
	Check(Is(bag.Until(), Potion, Outcome::Refused, true, 0, Ask::Use), "refused again");
	bag.seen.shop = true;
	(void)bag.Tick();
	bag.Lose(Potion);
	bag.seen.gold = 130;
	Check(Is(bag.Tick(), Potion, Outcome::Sold, true, 30, Ask::Use), "sold after that, it was not drunk");
	Item cubed = Ring;
	cubed.place = Place::Cube;
	bag.items = {cubed};
	bag.seen.shop = false;
	(void)bag.Tick();
	bag.watch.Asked(cubed, bag.now, Ask::Use);
	(void)bag.Until();
	Check(bag.watch.AskedOf(cubed.id) == Ask::Nothing, "what a transmute may use up is not watched on");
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
	bag.down = true;
	for (int i = 0; i < 40; ++i) Check(bag.Tick().empty(), "while the key is down the click is not over, and nothing is refused");
	bag.down = false;
	Check(bag.Tick().empty() && Is(bag.Until(), Ring, Outcome::Refused, true), "the wait is from the key's end");
}
}

int main() {
	Uses();
	HeldKey();
	Drops();
	Sales();
	NoClaimWithoutASign();
	Refusals();
	SlowServer();
	LateAnswer();
	OthersSayIt();
	Passed();
}
