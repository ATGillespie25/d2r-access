#pragma once

#include "collision_world.h"

#include <cstdint>
#include <vector>

// Who stands on the loaded floor, by the presence markers the game puts on its collision map: a walk plans round those
// that have stood still a while, since the game walks through none. The terrain layer leaves them out. What does not
// block a walker, as a pet, is not among them. Pure logic, unit-tested without the game.
namespace D2RAccess::StandingUnits {
struct Marker {
	int x = 0, y = 0;
	uint16_t flags = 0;
	uint64_t since = 0, seen = 0; // seen here at every look from the one to the other
	// By its stamp; else a player, a townsperson's or a left one.
	bool Monster() const { return (flags & 0x100) != 0; }
	uint64_t StoodMs() const { return seen - since; }
};

// Every marker on the loaded floor now, whoever's it is.
std::vector<Marker> Read(const CollisionWorld::World& world);

// Policy, not game constants.
inline constexpr uint64_t StandMs = 400;   // GUESS: a cell takes a walking monster less than this
inline constexpr uint64_t LingerMs = 1000; // GUESS: who stood is taken to be there this long after it was last seen

class Watch {
public:
	// What a look shows. To be told of often: one that walks is known by not being where it was.
	void Note(const CollisionWorld::World& world, uint64_t now);
	// Those that stand still, and those that did until up to `linger` ms ago: one that shifts its feet in a doorway is
	// not to turn a walk round each time.
	std::vector<Marker> Standing(uint64_t linger = LingerMs) const;
	void Clear() { *this = {}; }
private:
	uint64_t session_ = 0, last_ = 0;
	int level_ = 0;
	std::vector<Marker> markers_;
};
}
