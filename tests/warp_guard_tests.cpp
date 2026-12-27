#include "warp_guard.h"
#include "test_support.h"

using namespace D2RAccess;
using WarpGuard::Busy;

int main() {
	Check(!Busy(1000, 0, 0), "no way out used: nothing waits");
	Check(Busy(2000 + WarpGuard::SettleMs - 1, 0, 2000), "arrived without D (waypoint or click): waits to settle");
	Check(!Busy(2000 + WarpGuard::SettleMs, 0, 2000), "arrived without D: settled");
	Check(Busy(1300, 1000, 0), "a second press before the level changes waits");
	Check(!Busy(1000 + WarpGuard::WaitMs, 1000, 0), "a use the game never took frees the way after the wait");
	Check(Busy(2000 + WarpGuard::SettleMs - 1, 1000, 2000), "just arrived: the way back waits for the level to settle");
	Check(!Busy(2000 + WarpGuard::SettleMs, 1000, 2000), "settled: the way back can be taken");
	Check(Busy(5200, 5000, 500), "a level change from before the use does not free it");
	Check(WarpGuard::Left(2500, 1000, 2000) == WarpGuard::SettleMs - 500 && WarpGuard::Left(1300, 1000, 0) == WarpGuard::WaitMs - 300 && WarpGuard::Left(1300, 0, 0) == 0,
		"how long is left");
	Passed();
	return 0;
}
