#include "carried_walk.h"
#include "test_support.h"

using D2RAccess::CarriedWalk;
using Next = CarriedWalk::Next;

namespace {
constexpr uint64_t Game = 7, Now = 10'000;
constexpr int Tamoe = 7, Gate = 26;
constexpr uint32_t ToGate = 26, ToCloister = 27;

void GoesOn() {
	CarriedWalk walk;
	Check(!walk.Active() && !walk.Crossed(Game, Tamoe) && walk.Tick(Game, Tamoe, true, true, Now) == Next::Nothing, "nothing carried, nothing to do");
	walk.Cross(Game, Tamoe, ToGate);
	Check(walk.Active() && walk.Tick(Game, Tamoe, true, true, Now) == Next::Nothing, "while the border is being crossed it waits");
	Check(walk.Crossed(Game, Tamoe) == ToGate && !walk.Crossed(Game, 8) && !walk.Crossed(Game + 1, Tamoe), "crossed out of that level, in that game, it goes on");
	walk.Arrive(Game, Gate, ToCloister, Now);
	Check(!walk.Crossed(Game, Gate), "what waits for its exit is not crossing any more");
	Check(walk.Tick(Game, Gate, true, false, Now) == Next::Look && walk.Destination() == ToCloister, "on the level it looks for its exit");
	Check(walk.Tick(Game, Gate, true, false, Now + CarriedWalk::WaitMs) == Next::Look
		&& walk.Tick(Game, Gate, true, false, Now + CarriedWalk::WaitMs + 1) == Next::GiveUp, "for a while, and then says so");
}

void Ends() {
	CarriedWalk walk;
	walk.Cross(Game, Tamoe, ToGate);
	Check(walk.Tick(Game, Tamoe, true, false, Now) == Next::Drop, "a border not got across ends it: it does not set out minutes later");
	walk.Arrive(Game, Gate, ToCloister, Now);
	Check(walk.Tick(Game, Gate, false, false, Now) == Next::Drop, "so does another order");
	Check(walk.Tick(Game, Tamoe, true, false, Now) == Next::Drop && walk.Tick(Game + 1, Gate, true, false, Now) == Next::Drop, "another level and another game");
	walk.Clear();
	Check(!walk.Active() && walk.Tick(Game, Gate, true, false, Now) == Next::Nothing, "stopped, it is gone");
	walk.Cross(Game, Tamoe, ToGate);
	walk.Clear();
	Check(!walk.Crossed(Game, Tamoe), "stopped at the border, the crossing carries nothing on");
}
}

int main() {
	GoesOn();
	Ends();
	Passed();
}
