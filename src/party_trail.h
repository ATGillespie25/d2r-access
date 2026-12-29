#pragma once

#include "known_ground.h"
#include "native_rooms.h"
#include "collision_world.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

// Where the party's other members have stood this game, and the rooms that puts on their screens: ground
// they explored counts as known to the player (known_ground.h). Kept for the game, never on disk.
// docs/exploration.md#friends-ground
// Pure logic, unit-tested without the game.
namespace D2RAccess::PartyTrail {
using NativeRooms::Room;
using CollisionWorld::Position;

// Policy. Points are kept on a coarse grid, once each: the screen round one is some 35 cells to a side.
inline constexpr int PointCells = 8;
// A level holds no more than this many, some 260,000 cells of ground stood on.
inline constexpr size_t MaxPoints = 4096;
// Two places this far apart at most are joined by the line between them. Nearer than some 45 the screens
// round them meet anyway; further than this a line may cross ground nobody walked.
inline constexpr double JoinWithin = 80;
// The fastest a member is taken to run, in cells a second; anything faster was a teleport or a portal.
// MEASURED on a run without faster-run items: 12 to 14 (docs/keyboard-unbuilt.md, 2026-10-01). The rest is
// room for faster run and Vigor. INFERRED, not measured.
inline constexpr double RunPace = 25;

// One member as read in one poll.
struct Sample {
	uint32_t member = 0;
	int level = 0;
	Position at;        // zero while the server has sent none
	bool live = false;  // the unit itself, loaded here; otherwise the party roster's word
	bool party = false; // of the player's own party
};
// A member's place in the roster changed, `afterMs` since it last did: how often the game sends it is not
// known, and this is what the log answers it with.
struct Moved { uint32_t member = 0; int level = 0; Position at; uint64_t afterMs = 0; };

class Ledger {
public:
	// One poll of the game `session`, played by the character `self`.
	void Observe(uint64_t session, uint32_t self, const std::vector<Sample>& samples, uint64_t now);
	// The rooms of `level` that a member's screen has touched, by all the rooms it was ever asked with: callers read
	// the level at different moments, and one list may be shorter than another or, unread, empty. Points off every
	// room are passed over: a level's number and a place in it reach the client apart.
	const KnownGround::Ids& Touched(int level, const std::vector<Room>& rooms);
	// How many times a point was held against a room so far: what Touched costs, for its test.
	uint64_t Compared() const { return compared_; }
	size_t Points(int level) const;
	// The level that has just taken all it holds, once a level; 0 for none.
	int TakeFull();
	std::vector<Moved> TakeMoved();
	void Forget(int level);
	void Clear() { *this = {}; }
private:
	struct Level {
		std::vector<Position> points;
		std::set<uint64_t> seen; // the same, to keep each once
		bool full = false;
		// The level's rooms met so far, and what the points held against them found; `inside` says of each of
		// those points whether it is in one of the rooms.
		std::vector<Room> rooms;
		std::map<uint64_t, size_t> index; // into `rooms`, by id
		std::vector<bool> inside;
		KnownGround::Ids touched;
	};
	std::vector<Room> Meet(Level& level, const std::vector<Room>& rooms);
	bool Inside(Position at, const std::vector<Room>& rooms);
	void Touch(Position at, const std::vector<Room>& rooms, KnownGround::Ids& touched);
	struct Member {
		// The last place taken, and when they may have left it.
		int level = 0;
		Position at;
		uint64_t since = 0;
		// The roster's own last word.
		bool listed = false, stale = false;
		int rosterLevel = 0;
		Position rosterAt;
		uint64_t rosterMs = 0;
	};
	void Follow(Member& member, const Sample& sample, uint64_t since, uint64_t now);
	bool Current(Member& member, const Sample& sample, uint64_t now);
	void Keep(int level, Position at);
	uint64_t session_ = 0;
	std::map<int, Level> levels_;
	std::map<uint32_t, Member> members_;
	std::vector<Moved> moved_;
	int full_ = 0;
	uint64_t compared_ = 0;
};
}
