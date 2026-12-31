#include "look_due.h"

#include <cmath>

namespace D2RAccess::LookDue {
namespace {
using At = std::optional<CollisionWorld::Position>;
bool SameCell(const At& a, const At& b) {
	return a.has_value() == b.has_value() && (!a || (std::floor(a->x) == std::floor(b->x) && std::floor(a->y) == std::floor(b->y)));
}
}

bool Watch::Changed(const Facts& facts) const {
	if (facts.able != seen_.able || facts.living != seen_.living || !SameCell(facts.player, seen_.player)) return true;
	// Another thing gone for is the last look's own doing.
	return facts.thing == seen_.thing && !SameCell(facts.thingAt, seen_.thingAt);
}

bool Watch::Due(const Facts& facts) {
	const bool orders = facts.orderFrom && facts.now >= facts.orderFrom && seen_.now < facts.orderFrom;
	const bool waits = facts.waits && facts.able != Able::Busy;
	if (!asked_ && !waits && !orders && !Changed(facts) && facts.now - seen_.now < RestMs) {
		if (facts.thing != seen_.thing) { seen_.thing = facts.thing; seen_.thingAt = facts.thingAt; }
		return false;
	}
	asked_ = false;
	seen_ = facts;
	return true;
}
}
