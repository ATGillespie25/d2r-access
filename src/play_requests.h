#pragma once

#include "hold_stack.h"
#include "play_command.h"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <mutex>
#include <optional>
#include <span>

namespace D2RAccess::Play {
// What was asked for and not taken yet: the way every key, console line and pad button reaches
// keyboard play. The input callbacks fill it, on whatever thread they come, and the update
// empties it. It never allocates, so it is safe to clear after a fault.
class Requests {
public:
	// Policy: more than a hand presses in one slow update. Past it the oldest is dropped, so
	// the last thing pressed, which may be the stop key, is never the one lost.
	static constexpr size_t Capacity = 8;

	// For the next update. The same command as the last one waiting counts once: a key held
	// down repeats its press, and a slow update must not turn that into a row of steps.
	void Post(Command command);
	// Kept until the game is in play, one at a time: the console it is typed in is not play.
	void PostInPlay(Command command);
	// The oldest one waiting; one an update, so two pressed together are both carried out.
	Command Take(bool inPlay);

	// A hold, or what a key does once a press, goes down. True for the first press only: a held key
	// repeats its press. `key` is the key's code, for ReleaseLost; 0 for a device that always
	// reports its releases. An assignment takes the skill key of its slot down with it, which begins nothing.
	bool Down(Command command, uint32_t key);
	void Up(Command command);
	// The describe key's press has been taken and it has not come up since. Its release ends it only in ReleaseLost,
	// once the key was seen up at two updates, so that a skill key's press that comes late is still described.
	bool Describing() const;
	// A skill key's first press that counts, while describing: true when it asks what the skill is. It then casts
	// nothing and is spent until it has come up. False, and the press is a cast as ever, when not describing or when
	// its skill is already held: the repeats of a cast under way stay that.
	bool Describes(Command skill, uint32_t key, bool describing);
	// A release as the loader reports it. One of a hold whose key is still down is not believed: Shift pressed
	// meanwhile may bring it. ReleaseLost, every update, ends that hold once the key is up.
	void Released(Command command, bool (*down)(uint32_t key));
	bool Held(Command command) const;
	// Whether a press as the loader reports it counts. One made out of play spends its key: the repeats of a key
	// held on into play are no press there, whatever command they now have. A key held on gets no command in
	// play until it has come up. Out of play every press counts.
	bool Takes(uint32_t key, bool inPlay);
	// Spends a key whose press was answered once for all: let go of Ctrl before R and R's repeats would be its skill's.
	void Spend(uint32_t key);
	// Spends every key that is down, for a press nobody reported: a chat or a menu had the keyboard.
	void Spend(bool (*down)(uint32_t key));
	// A release as the loader reports it: the key is spent no more, unless it is still down.
	void Unspend(uint32_t key, bool (*down)(uint32_t key));
	// Asks the update to begin what the hold does, and takes that request, once. From Begin until it
	// comes up the hold is one of those Latest chooses from.
	// `arrow`: the way the arrows held with it point. Whether the key for away is held is known here.
	void Begin(Command hold, bool inPlace = false, CollisionWorld::Position arrow = {});
	bool TakeBegun(Command hold);
	// The one of them begun first, so asked until there is none every press is taken, in order. One let go
	// again before the look counts too.
	std::optional<HeldPress> TakeBegun(std::span<const Command> of);
	// The hold that has the character: the last one begun of those still down.
	std::optional<HeldPress> Latest() const;
	// Lets go of those whose key is no longer down though nobody said it came up: the
	// window lost focus, or a menu took the keyboard. The spent keys too.
	void ReleaseLost(bool (*down)(uint32_t key));
	void ReleaseHolds(); // the spent keys stay spent

	void Clear();

private:
	struct Hold { bool held = false; uint32_t key = 0; };
	Hold* Of(Command command);

	mutable std::mutex mutex_;
	std::array<Command, Capacity> waiting_{};
	size_t count_ = 0;
	Command deferred_ = Command::None;
	std::array<Hold, std::size(Holds) + std::size(Onces)> holds_{};
	std::bitset<256> spent_; // by key code; Windows has no more of them
	bool describeReleased_ = false; // the describe key's release has come, and ReleaseLost has not ended it yet
	int describeUp_ = 0;            // updates in a row that saw that key up
	HoldStack stack_;
	std::array<HeldPress, Capacity> begun_{}; // the oldest first
	size_t beguns_ = 0;
};
}
