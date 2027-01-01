#pragma once

#include "ground_items.h"
#include "speech_strings.h"

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

// Loot said as it lands on screen (docs/speech-design.md, 10.5): others can take it, so it can't wait
// for a jump. What fell is a drop, as the game shows by its mode; what came into sight lying there, or out of the player's
// hand, is none. Pure.
namespace D2RAccess::Drops {
// The least equipment that is said. Quest items and runes are at every level but Off.
enum class Level { MagicUp, RareUp, SetUnique, Off, Count };
// The screen's edge is about 16 yards away (docs/speech-design.md, 2.7), 24 collision units.
inline constexpr double OnScreen = 24;
// Further than anyone walks between two looks: a teleport, or a while spent in a menu.
inline constexpr double Jumped = 10;

// Which drops outrank others: 0 for one that isn't said at this level.
int Rank(const GroundItems::Item& item, Level level);

class Watch {
public:
	// The drops to say now, the best first; empty nearly always. Those of one kill or chest are one phrase, which waits for
	// what was still falling as the first of them landed. `held` is the item in the player's hand, 0 for none.
	std::vector<GroundItems::Item> Update(const GroundItems::Snapshot& snapshot, Level level, uint32_t held);
	// What the player holds while nothing is read: put down behind a menu, it is no drop.
	void Hold(uint32_t held) { if (held) known_.insert(held); }
	// Nothing was looked at for a while, behind a menu say: what lies there next and was not there before fell meanwhile.
	void Missed() { missed_ = true; }
	void Reset() { *this = {}; }
	// Worth saying, new on a part of the screen that was looked at before, and never seen to fall: the last look's, for the
	// log alone. It may have come late with its room, which looks the same from here, so it isn't said.
	const std::vector<uint32_t>& Unseen() const { return unseen_; }
	// Some worth saying are falling, or have landed and are not said.
	bool Waits() const { return !falling_.empty() || !landed_.empty(); }
private:
	std::unordered_set<uint32_t> known_, falling_;
	std::vector<uint32_t> landed_; // waiting to be said
	std::vector<uint32_t> pile_;   // and what they wait for
	std::vector<uint32_t> unseen_;
	GroundItems::Point player_;
	bool started_ = false, missed_ = false;
};

// "unique, Ring, right": a drop, and where it lies from the player; nothing when it is off the screen.
std::string Say(const GroundItems::Item& drop, GroundItems::Point player, const Strings::Table& strings);
}
