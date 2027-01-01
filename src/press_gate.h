#pragma once

#include <array>
#include <atomic>
#include <cstdint>

// Which presses of a menu's keys are anew, and whether one can act yet. Told by what has happened, never by how long
// ago. Pure. docs/menus.md#a-second-press
namespace D2RAccess::PressGate {
// A key that is held repeats its press. One is anew when the key has come up since the last that was taken. Any thread:
// the loader reports a key coming up, as the game's window does.
class Presses {
public:
	bool Take(unsigned key) { const uint32_t bit = 1u << key; return (down_.fetch_or(bit) & bit) == 0; }
	void LetGo(unsigned key) { down_.fetch_and(~(1u << key)); }
private:
	std::atomic<uint32_t> down_{0};
};

// The keys that the loader took such presses from, by what they do: a key can be bound anew, and its coming up is not always
// reported. Looked at in every update, a key that is up is let go whoever missed it. Key code 0 is no key.
template<size_t Uses> class Bound {
public:
	void Took(size_t use, uint32_t key) { keys_[use] = key; }
	template<typename Down, typename LetGo> void Look(Down&& down, LetGo&& letGo) const {
		for (size_t use = 0; use < Uses; ++use)
			if (const uint32_t key = keys_[use]; key && !down(key)) letGo(use);
	}
private:
	std::array<std::atomic<uint32_t>, Uses> keys_{};
};

struct Before {
	bool underWay = false; // the last press's click on this very place is not over
	bool onItem = false;   // this press would act on an item, or with one in hand
	bool owed = false;     // what came of the last press on an item is still to be told
	bool followUp = false; // no key has moved the cursor since the last press
	bool another = false;  // the item here is not the one that press was on
	bool named = false;    // the player has been told what is here
};
// A click now could act on a thing other than the one named last, or twice on one that takes a single press.
inline bool NotYet(const Before& before) {
	return before.underWay || (before.onItem && before.owed) || (before.followUp && before.another && !before.named);
}
}
