#pragma once

#include "answer_wait.h"
#include "inventory_arrivals.h"

#include <cstdint>
#include <functional>
#include <vector>

// What became of an item that was sold, dropped or sent away without passing through the hand, judged only from what
// the world shows: the item on the ground, or gone while the gold rose. Pure state; the service reads and speaks.
// docs/inventory.md#sold-and-dropped
namespace D2RAccess::InventoryMoves {
using InventoryArrivals::Item;

enum class Outcome {
	Dropped,
	Sold,
	Refused, // the player asked, and it still lies where it lay
	Used,    // the player asked for it to be used, and it is no longer theirs
	Gone,    // no longer the player's, and no more was seen
	Quiet,   // in another place of the player's or in hand, which has its own notice
};
// What the player asked for with a key: that the item goes somewhere, or that it is used.
enum class Ask : uint8_t { Nothing, Move, Use };
// What is known beforehand of an item that is to be used.
enum class Kind : uint8_t {
	Plain,
	Useless, // no right click uses it: the game sends no order for it
	Stays,   // it may work and stay, as a tome does, so that it lies where it lay says nothing
};
struct Result { Item item; Outcome outcome = Outcome::Quiet; Ask asked = Ask::Nothing; int gold = 0; }; // `gold`: what it brought, 0 when that can't be told

struct Seen {
	const std::vector<Item>* before = nullptr; // the player's items at the last look, null when that can't be compared
	const std::vector<Item>* items = nullptr;  // ... and now, never null
	uint32_t held = 0;                         // runtime id in hand
	int gold = -1;                             // carried, below 0 when unreadable
	bool shop = false;
	std::function<bool(uint32_t)> grounded; // lies on the ground, or is falling to it
	std::function<bool(uint32_t)> carried;  // the player's in any place, one `items` leaves out among them
};

class Watch {
public:
	// Policy, for a guest, for what may work and stay, and for all that is asked with Ctrl or Shift: nothing changed within a
	// second is a refusal. Of a potion a host sees its game answer, and what no right click uses is known without (answer_wait.h).
	static constexpr uint64_t GuestMs = 1000;
	// Policy: long enough for the server to put it on the ground or pay for it.
	static constexpr uint64_t GoneMs = 1500;
	// Policy: gold and item change a look or two apart; an older rise belongs to something else.
	static constexpr uint64_t PaidMs = 500;
	// The player pressed the key that sells, moves or drops `item`, or the one that uses it.
	void Asked(const Item& item, uint64_t now, Ask ask = Ask::Move, Kind kind = Kind::Plain);
	// What was asked for with this item, also once it was refused: what still comes of it is the late answer.
	Ask AskedOf(uint32_t id) const;
	bool Asks() const; // an answer is still owed, about any item
	// Every update: whether what was asked for has an answer by now, for Tick to tell. `down`: the click isn't over, and the
	// game answers it as the button comes up. Of `seen` only the items, the hand and `grounded` are read.
	bool Look(const Seen& seen, bool down, const AnswerClock& now);
	// Another notice says what became of it.
	void Forget(uint32_t id);
	bool Busy() const; // something is still waited for
	std::vector<Result> Tick(const Seen& seen, uint64_t now);
	void Reset() { *this = {}; }
private:
	struct Waiting {
		Item item;
		Ask asked = Ask::Nothing;
		Kind kind = Kind::Plain;
		uint64_t since = 0; // it was gone; for one still there, that it was asked for
		bool gone = false;
		bool up = false;      // the click is over, and `wait` runs
		bool over = false;    // no answer is coming any more
		bool refused = false; // and that was told. It is watched on, for an answer that comes late after all
		AnswerWait wait;
	};
	void Compare(const Seen& seen, uint64_t now);
	std::vector<Waiting> waiting_;
	int gold_ = -1, rise_ = 0;
	uint64_t roseAt_ = 0;
};
}
