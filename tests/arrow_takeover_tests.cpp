#include "movement_service.h"
#include "test_support.h"

using D2RAccess::MovementService::ArrowsEnd;
using D2RAccess::MovementService::Mode;

int main() {
	for (const Mode mode : {Mode::Walk, Mode::Interact, Mode::Explore, Mode::Retreat, Mode::Approach})
		Check(ArrowsEnd(mode, false), "an arrow ends a walk");
	Check(ArrowsEnd(Mode::Fight, true), "and one blow on its way up to the enemy");
	Check(!ArrowsEnd(Mode::Fight, false), "but not a fight whose key is held");
	Passed();
}
