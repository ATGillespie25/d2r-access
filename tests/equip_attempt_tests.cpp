#include "equip_attempt.h"
#include "slow_game.h"
#include "test_support.h"

using namespace D2RAccess::EquipAttempt;

namespace {
constexpr uint32_t Sword = 7, Helm = 9;

struct Hand {
	SlowGame game;
	Tracker tracker;
	uint32_t held = 0;
	bool Tick(bool down = false, bool known = false) { return tracker.Update(held, down, game.Next(), known); }
	// How long until it was refused, 0 when it wasn't within 2 s.
	uint64_t Refused(bool known = false) {
		for (const uint64_t from = game.ms; game.ms - from < 2000;) if (Tick(false, known)) return game.ms - from;
		return 0;
	}
};

void Refusals() {
	Hand hand{.held = Sword};
	Check(!hand.Refused(), "holding an item is not an attempt");
	hand.tracker.Press(Sword);
	Check(hand.tracker.Waits(), "a press on a slot with something in hand is owed an answer");
	const uint64_t waited = hand.Refused();
	Check(waited && waited <= 120 && !hand.tracker.Waits(), "the same item still in hand after the game's turn was refused");
	Check(!hand.Refused(), "and it is reported once");
	hand.tracker.Press(Sword);
	for (int i = 0; i < 100; ++i) Check(!hand.Tick(true), "while the key is down the click is not over");
	Check(hand.Refused() != 0, "the wait is from the key's end");
}

// 2026-12-31: "In hand", and half a second later "Cannot equip", 6 of 6. The item in hand was looked at after the click.
void TakenOff() {
	Hand hand;
	hand.tracker.Press(0);
	Check(!hand.tracker.Waits() && !hand.Tick(true), "a press with an empty hand takes the item off");
	hand.held = Sword;
	Check(!hand.Tick() && !hand.Refused(), "and what is then in hand was not refused");
}

void Taken() {
	Hand hand{.held = Sword};
	hand.tracker.Press(Sword);
	(void)hand.Tick();
	hand.held = 0;
	Check(!hand.Tick() && !hand.tracker.Waits() && !hand.Refused(), "an emptied hand means the item was taken");
	hand.held = Sword;
	hand.tracker.Press(Sword);
	(void)hand.Tick();
	hand.held = Helm;
	Check(!hand.Tick() && !hand.Refused(), "a swap puts the old item in hand, which is not a refusal");
	hand.tracker.Press(Helm);
	Check(!hand.tracker.Update(std::nullopt, false, hand.game.Next()) && hand.tracker.Waits(), "a hand that can't be read answers nothing");
	hand.tracker.Reset();
	Check(!hand.Refused(), "leaving the inventory forgets it");
}

void SlowServers() {
	Hand slow{.game = {.turnMs = 900}, .held = Sword};
	slow.tracker.Press(Sword);
	for (const uint64_t from = slow.game.ms; slow.game.ms - from < 800;) Check(!slow.Tick(), "a slow server is no refusal");
	slow.held = 0;
	Check(!slow.Tick() && !slow.tracker.Waits(), "and its late answer counts");

	Hand guest{.game = {.host = false}, .held = Sword};
	guest.tracker.Press(Sword);
	Check(guest.Refused() >= GuestMs, "a guest waits its time");
	guest.tracker.Press(Sword);
	const uint64_t known = guest.Refused(true);
	Check(known && known <= 100, "but not where the item's own words say it");
}
}

int main() {
	Refusals();
	TakenOff();
	Taken();
	SlowServers();
	Passed();
}
