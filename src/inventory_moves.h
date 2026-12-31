#pragma once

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
	// Policy, as for the other orders (docs/speech-design.md, 10.2): nothing changed within a second is a refusal.
	static constexpr uint64_t RefusedMs = 1000;
	// Policy: long enough for the server to put it on the ground or pay for it.
	static constexpr uint64_t GoneMs = 1500;
	// Policy: gold and item change a look or two apart; an older rise belongs to something else.
	static constexpr uint64_t PaidMs = 500;
	// The player pressed the key that sells, moves or drops `item`, or the one that uses it.
	void Asked(const Item& item, uint64_t now, Ask ask = Ask::Move);
	bool Asks(uint32_t id) const;
	bool Asks() const; // about any item
	// The key is still down: the game answers a click as the button is let go, so the wait is counted from then.
	void Held(uint64_t now);
	// Another notice says what became of it.
	void Forget(uint32_t id);
	bool Busy() const { return !waiting_.empty(); }
	std::vector<Result> Tick(const Seen& seen, uint64_t now);
	void Reset() { *this = {}; }
private:
	struct Waiting { Item item; Ask asked = Ask::Nothing; uint64_t since = 0; bool gone = false; };
	void Look(const Seen& seen, uint64_t now);
	std::vector<Waiting> waiting_;
	int gold_ = -1, rise_ = 0;
	uint64_t roseAt_ = 0;
};
}
