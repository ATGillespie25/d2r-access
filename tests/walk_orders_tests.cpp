#include "walk_orders.h"

#include "body_state.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_world.h"
#include "test_support.h"

// On whose order the character walks, and what stops it.
using namespace D2RAccess;
using CollisionWorld::Position;
using WalkOrders::By;

namespace {
int halts = 0, orders = 0;
bool taken = true;
}

namespace D2RAccess::NativeActions {
bool MoveTo(Position, bool, bool) { ++orders; return taken; }
bool Halt() { ++halts; return true; }
}
namespace D2RAccess::BodyState {
const Reading& Now() { static const Reading standing{}; return standing; }
}
namespace D2RAccess::NativeEntities {
bool Read(uint32_t, uint64_t, std::vector<EntityRadar::Entity>&, const Reach&) { return false; }
bool ReadRosterCorpses(uint32_t, std::vector<CorpseMemory::Owner>&) { return false; }
}
namespace D2RAccess::NativeWorld {
bool Read(uint32_t, uint64_t, int, CollisionWorld::World&, Diagnostics*) { return false; }
bool ClearCell(int, int, uint16_t) noexcept { return false; }
}

namespace {
bool Send(By by) {
	return WalkOrders::Order(by, {}, {}, {10, 10}, 1000);
}

void OnlyItsOwn() {
	Check(WalkOrders::Walking() == By::Nobody && !WalkOrders::Stand(By::Arrows) && halts == 0, "one that nobody sent is not stopped");
	Check(!WalkOrders::Stand(By::Nobody) && halts == 0, "nor on nobody's behalf");
	Check(Send(By::Arrows) && orders == 1 && WalkOrders::Walking() == By::Arrows, "an order says whose walk it is");
	Check(!WalkOrders::Stand(By::Fight) && halts == 0 && WalkOrders::Walking() == By::Arrows, "another does not stop it");
	Check(WalkOrders::Stand(By::Arrows) && halts == 1, "its own does");
	Check(!WalkOrders::Stand(By::Arrows) && halts == 1, "once");
}

void TheLastHasIt() {
	halts = 0;
	Send(By::Arrows);
	Send(By::Walk);
	Check(!WalkOrders::Stand(By::Arrows) && halts == 0, "an arrow that comes up does not stop the walk begun since");
	taken = false;
	Check(!Send(By::Hold) && WalkOrders::Walking() == By::Walk, "an order the game did not take changes nothing");
	taken = true;
	WalkOrders::Claim(By::Hold);
	Check(WalkOrders::Stand(By::Hold) && halts == 1, "S stops what it took the character from");
}

void Over() {
	halts = 0;
	Send(By::Fight);
	WalkOrders::Overtaken();
	Check(!WalkOrders::Stand(By::Fight) && halts == 0, "a blow sent since is not cut short");
	Send(By::Walk);
	WalkOrders::EnterLevel();
	Check(WalkOrders::Walking() == By::Nobody && !WalkOrders::Stand(By::Walk) && halts == 0, "the walk over a border ends with the level");
	WalkOrders::StandStill();
	Check(halts == 1, "the stop key stops one that nobody sent, too");
	Send(By::Hold);
	WalkOrders::StandStill();
	Check(halts == 2 && WalkOrders::Walking() == By::Nobody, "and whoever had it");
}
}

int main() {
	OnlyItsOwn();
	TheLastHasIt();
	Over();
	Passed();
	return 0;
}
