#pragma once

#include <cstdint>

// A walk to a level only passed through goes on across its border to the exit beyond. This keeps what it
// goes on to, and says when it is over. Pure logic; movement_service.cpp reads the world and walks.
// docs/level-exits.md#pass-through-levels
namespace D2RAccess {
class CarriedWalk {
public:
	// Policy: time for the exit gone through to be read again on the other side.
	static constexpr uint64_t WaitMs = 3000;

	enum class Next {
		Nothing, // none is carried, or it is still crossing
		Look,    // for the exit to `Destination`, on this level
		GiveUp,  // that exit was not read in time: to be said
		Drop,    // over without a word: the border was not got across, or something else has the character
	};

	// The walk came to the border of `level` and is being sent across it, toward `destination`.
	void Cross(uint64_t session, int level, uint32_t destination);
	// What a walk that has just crossed out of `cameFrom` was going to; 0 when none was.
	uint32_t Crossed(uint64_t session, int cameFrom) const;
	// It is on `level` now and goes on to `destination` there.
	void Arrive(uint64_t session, int level, uint32_t destination, uint64_t now);
	// Every update in play. `crossing`: the order across the border has had no answer yet (ActWatch::Owes).
	Next Tick(uint64_t session, int level, bool idle, bool crossing, uint64_t now);

	bool Active() const { return destination_ != 0; }
	uint32_t Destination() const { return destination_; }
	void Clear() noexcept { *this = {}; }
private:
	uint64_t session_ = 0, since_ = 0;
	uint32_t destination_ = 0; // 0 when none is carried
	int level_ = 0;
	bool arrived_ = false;
};
}
