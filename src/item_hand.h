#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

// What became of the item in hand, and the names the game's tooltips gave:
// the game shows no tooltip while an item is in hand. Pure state.
// docs/inventory.md#socketing
namespace D2RAccess::ItemHand {

// An item the focus rests on: its runtime id (0 for none), sockets and stack size.
inline constexpr uint32_t UnknownFilled = UINT32_MAX; // filled sockets that could not be read
struct Under { uint32_t id = 0, sockets = 0, filled = 0; int quantity = 0; };

enum class Outcome { None, Placed, Socketed, Merged, Swapped, Thrown };

// `heldBefore`/`heldNow`: runtime id in hand (0 when empty). `before`: what the
// focus rested on while the hand was full; `after`: what it rests on now.
// `filler`: the item in hand was a gem, rune or jewel. `dropPressed`: the drop
// button was what emptied the hand.
Outcome Resolve(uint32_t heldBefore, uint32_t heldNow, const Under& before, const Under& after, bool filler, bool dropPressed);

// Where an item went that left the hand with none of the other outcomes. The focus doesn't tell:
// the mouse may have let it fall outside the panel, or put it in another cell.
class Settling {
public:
	// Policy: long enough for the game to put the item somewhere, short enough to answer the press.
	static constexpr uint64_t WaitMs = 400;
	// Policy: one that is nowhere yet may still be on its way to the ground or being paid for.
	static constexpr uint64_t LostMs = 1500;
	struct Seen {
		bool focused = false; // the thing under the focus is this item
		bool carried = false; // among the player's own items
		bool grounded = false; // on the ground, or falling to it
		bool paid = false; // a shop is open and the gold rose since it was in hand
	};
	enum class Answer { None, Placed, Dropped, Sold, Released };
	void Start(uint32_t id, uint64_t now) { id_ = id; since_ = now; }
	void Cancel() { id_ = 0; }
	uint32_t Id() const { return id_; }
	// An answer may still come. Past LostMs it has had its time, whether or not the cursor was looked at since.
	bool Waits(uint64_t now) const { return id_ && now < since_ + LostMs; }
	// Released: it left the hand, and no more is known. None while it may still turn up.
	Answer Tick(const Seen& seen, uint64_t now);
private:
	uint32_t id_ = 0;
	uint64_t since_ = 0;
};

// Generated names by runtime id, trusted only while the item's table name and
// quality still match, so a recycled id from another game is not misnamed.
class Names {
public:
	void Remember(uint32_t id, const std::string& base, uint32_t quality, const std::string& name);
	// The same, unless the item has a name already: for one that says less than its tooltip.
	void Offer(uint32_t id, const std::string& base, uint32_t quality, const std::string& name) {
		if (Recall(id, base, quality).empty()) Remember(id, base, quality, name);
	}
	std::string Recall(uint32_t id, const std::string& base, uint32_t quality) const;
	void Clear() { names_.clear(); }

private:
	struct Known { std::string base; uint32_t quality = 0; std::string name; };
	std::unordered_map<uint32_t, Known> names_;
};

}
