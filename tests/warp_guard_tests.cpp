#include "warp_guard.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace WarpGuard;

int main() {
	Check(SettleMs(Way::Portal) == PortalSettleMs && SettleMs(Way::Stairs) == StairsSettleMs, "each kind of way out has its own time to settle");
	Check(SettleMs(Way::Unknown) >= PortalSettleMs && SettleMs(Way::Unknown) >= StairsSettleMs, "one that can't be told waits the longer of the two");
	Check(PortalSettleMs >= 75 * 1000 / 25, "a portal is refused by the server for 75 frames after one was used");
	for (const Way way : {Way::Portal, Way::Stairs, Way::Unknown}) {
		const uint64_t settle = SettleMs(way);
		Check(!Busy(way, 1000, 0, 0), "no way out used: nothing waits");
		Check(Busy(way, 2000 + settle - 1, 0, 2000), "arrived without D (waypoint or click): waits to settle");
		Check(!Busy(way, 2000 + settle, 0, 2000), "arrived without D: settled");
		Check(Busy(way, 1300, 1000, 0), "a second press before the level changes waits");
		Check(!Busy(way, 1000 + WaitMs, 1000, 0), "a use the game never took frees the way after the wait");
		Check(Busy(way, 2000 + settle - 1, 1000, 2000), "just arrived: the way back waits for the level to settle");
		Check(!Busy(way, 2000 + settle, 1000, 2000), "settled: the way back can be taken");
		Check(Busy(way, 5200, 5000, 500), "a level change from before the use does not free it");
		Check(Left(way, 2500, 1000, 2000) == settle - 500 && Left(way, 1300, 1000, 0) == WaitMs - 300 && Left(way, 1300, 0, 0) == 0, "how long is left");
	}
	Passed();
	return 0;
}
