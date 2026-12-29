#include "blocked_step.h"
#include "test_support.h"

using namespace D2RAccess::BlockedStep;
namespace {
constexpr double Diagonal = 0.70710678118654752;
constexpr D2RAccess::CollisionWorld::Position Up{-1, 0}, UpRight{-Diagonal, Diagonal};

// An arrow held on a level the player has stood on for a while.
struct Held {
	Watch watch;
	Look look{.heading = Up, .player = {100, 100}, .session = 1, .level = 5};
	Held() { (void)Wall(); watch.Release(); }
	Say Wall() { look.step = false; return watch.See(look); }
	Say Step(double dx) { look.step = true; look.player.x += dx; return watch.See(look); }
	int Said(int looks) { int said = 0; for (int i = 0; i < looks; ++i) said += Wall() != Say::Nothing; return said; }
};

void OncePerWall() {
	Held held;
	Check(held.Wall() == Say::Answer, "an arrow pressed into a wall is answered at its first look");
	Check(held.Said(50) == 0, "held on against it, nothing more is said");
	held.look.heading = UpRight;
	Check(held.Wall() == Say::Answer, "turned toward another way that is shut, it says so");
	Check(held.Said(50) == 0, "once");
	held.watch.Release();
	Check(held.Wall() == Say::Answer, "let go and pressed again, the press gets its answer");
}

void AfterWalking() {
	Held held;
	Check(held.Step(-8) == Say::Nothing && held.Step(-8) == Say::Nothing, "a step is no news");
	Check(held.Wall() == Say::News, "the wall at the end of a walk waits its turn");
	Check(held.Step(-1) == Say::Nothing && held.Wall() == Say::Nothing, "a shuffle of a cell is still the same wall");
	Check(held.Step(-AnotherWall) == Say::Nothing && held.Wall() == Say::News, "moved off, the next wall is another");
	Check(held.Step(AnotherWall) == Say::Nothing && held.Wall() == Say::News, "and so is the first, come back to");
	(void)held.Step(-8);
	held.look.heading = UpRight;
	Check(held.Wall() == Say::Answer, "a turn into a wall in the middle of a walk is a press, and answered as one");
	held.look.heading = Up;
	Check(held.Step(-8) == Say::Nothing && held.Wall() == Say::News, "the walk after a turn ends in news");
}

void WhatIsNoWall() {
	Held held;
	held.look.quiet = true;
	Check(held.Said(10) == 0, "in the middle of a blow, or dead, nothing is said");
	held.look.quiet = false;
	Check(held.Wall() == Say::Answer, "and the wall is told once the blow is over");
	held.look.level = 6;
	Check(held.Wall() == Say::Nothing, "the first look at a new area proves nothing: its floor is still loading");
	Check(held.Wall() != Say::Nothing && held.Said(10) == 0, "the second does, once");
	held.look.session = 2;
	Check(held.Wall() == Say::Nothing, "nor the first of another game");
	held.look.level = 7;
	held.look.step = true;
	Check(held.watch.See(held.look) == Say::Nothing && held.Wall() == Say::News, "an area walked into has been looked at");
}
}

int main() {
	OncePerWall();
	AfterWalking();
	WhatIsNoWall();
	Passed();
}
