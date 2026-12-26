#include "carried_walk.h"

namespace D2RAccess {
void CarriedWalk::Cross(uint64_t session, int level, uint32_t destination) {
	*this = {};
	session_ = session;
	level_ = level;
	destination_ = destination;
}

uint32_t CarriedWalk::Crossed(uint64_t session, int cameFrom) const {
	return !arrived_ && session == session_ && cameFrom == level_ ? destination_ : 0;
}

void CarriedWalk::Arrive(uint64_t session, int level, uint32_t destination, uint64_t now) {
	Cross(session, level, destination);
	since_ = now;
	arrived_ = true;
}

CarriedWalk::Next CarriedWalk::Tick(uint64_t session, int level, bool idle, bool crossing, uint64_t now) {
	if (!Active()) return Next::Nothing;
	if (session != session_ || level != level_ || !idle) return Next::Drop;
	if (!arrived_) return crossing ? Next::Nothing : Next::Drop;
	return now - since_ > WaitMs ? Next::GiveUp : Next::Look;
}
}
