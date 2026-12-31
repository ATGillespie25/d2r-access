#pragma once

#include "ground_items.h"
#include "speech_strings.h"

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

// Loot said as it lands on screen (docs/speech-design.md, 10.5): others can take it, so it can't wait
// for a jump. What was already lying there, or came out of the player's hand, is no drop. Pure.
namespace D2RAccess::Drops {
// The least equipment that is said. Quest items and runes are at every level but Off.
enum class Level { MagicUp, RareUp, SetUnique, Off, Count };
// The screen's edge is about 16 yards away (docs/speech-design.md, 2.7), 24 collision units.
inline constexpr double OnScreen = 24;
// Drops of one kill or chest are one phrase: it waits for the pile to settle, a second at the most.
inline constexpr uint64_t SettleMs = 300, MergeMs = 1000;
// After joining or changing area what is there is still being loaded, not dropped.
inline constexpr uint64_t ArrivalMs = 2000;
// Further than anyone walks between two looks: a teleport, or a while spent in a menu.
inline constexpr double Jumped = 10;

// Which drops outrank others: 0 for one that isn't said at this level.
int Rank(const GroundItems::Item& item, Level level);

class Watch {
public:
	// The drops to say now, the best first; empty nearly always. `held` is the item in the player's hand, 0 for none.
	std::vector<GroundItems::Item> Update(const GroundItems::Snapshot& snapshot, Level level, uint64_t now, uint32_t held);
	// What the player holds while nothing is read: put down behind a menu, it is no drop.
	void Hold(uint32_t held) { if (held) known_.insert(held); }
	void Reset() { *this = {}; }
	// Some have landed and are not said.
	bool Waits() const { return !landed_.empty(); }
private:
	std::unordered_set<uint32_t> known_;
	std::vector<uint32_t> landed_; // waiting to be said
	uint64_t firstLanded_ = 0, lastLanded_ = 0, arrived_ = 0;
	GroundItems::Point player_;
	bool started_ = false;
};

// "unique, Ring, right": a drop, and where it lies from the player; nothing when it is off the screen.
std::string Say(const GroundItems::Item& drop, GroundItems::Point player, const Strings::Table& strings);
}
