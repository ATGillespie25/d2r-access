#include "cast_gate.h"
#include "cast_sign.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace CastSign;
namespace Mode = GroundItemLayout;

namespace {
void Orders() {
	Check(IsSkillOrder(0x05) && IsSkillOrder(0x0D) && IsSkillOrder(0x0E) && IsSkillOrder(0x12) && IsSkillOrder(0x2D), "the orders that use a skill");
	Check(!IsSkillOrder(0x01) && !IsSkillOrder(0x03) && !IsSkillOrder(0x04) && !IsSkillOrder(0x13) && !IsSkillOrder(0x41), "a walk, a pickup and a use are none");
}

void WhetherTaken() {
	Check(Taken({7, Mode::Neutral}, {8, Mode::Cast}), "the game counts an order it takes");
	Check(Taken({7, Mode::Neutral}, {8, Mode::Neutral}), "whatever the character shows");
	Check(!Taken({7, Mode::Neutral}, {7, Mode::Neutral}), "and none it refuses, for want of mana say");
	Check(Taken({std::nullopt, Mode::Neutral}, {std::nullopt, Mode::Cast}), "without the count the cast itself tells");
	Check(!Taken({std::nullopt, Mode::Cast}, {std::nullopt, Mode::Cast}), "but not one that was under way already");
	Check(!Taken({std::nullopt, Mode::Neutral}, {std::nullopt, Mode::Walk}), "nor a walk up to the enemy");
}

void Lengths() {
	Check(LengthMs({0, 14 << 8, 256}) == 520, "14 frames at one a step: the last is not waited for");
	Check(LengthMs({0, 14 << 8, 256, true}) == 560, "but in a sequence it is");
	Check(LengthMs({0, 14 << 8, 512}) == 240, "twice as fast takes half as long");
	Check(LengthMs({2 << 8, 14 << 8, 256}) == 440, "one that begins further on is shorter");
	Check(LengthMs({0, 10 << 8, 300}) == 320, "a step begun is a whole one");
	Check(LengthMs({0, 256, 256}) == 40 && LengthMs({0, 256, 512}) == 40, "and none is shorter than one");
	Check(LengthMs({0, 0, 256}) == 0 && LengthMs({0, 14 << 8, 0}) == 0 && LengthMs({0, 14 << 8, -1}) == 0 && LengthMs({0, 1 << 24, 1}) == 0,
		"what makes no sense is not known");
}

void FallingMana() {
	Mana mana;
	mana.Start(1000);
	Check(!mana.Fell(1000) && !mana.Fell(1100), "mana that stays or comes back is no cast");
	Check(mana.Fell(1050) && mana.Fell(1300), "mana that fell is one, though it has come back since");
	mana.Start(std::nullopt);
	Check(!mana.Fell(500) && !mana.Fell(std::nullopt) && mana.Fell(400), "unread it says nothing");
}

void Gates() {
	CastGate::Gate gate;
	gate.Sent(1000, 520);
	gate.Tick(true, 1016);
	gate.Tick(false, 1032);
	Check(gate.Shut(), "a cast the character shows for one update only is not over");
	gate.Tick(false, 1520 + CastGate::GrainMs - 1);
	Check(gate.Shut(), "nor before its time, as coarse as the clock is");
	gate.Tick(false, 1520 + CastGate::GrainMs);
	Check(!gate.Shut(), "but then");
	gate.Sent(2000, 520);
	gate.Tick(true, 2600);
	Check(gate.Shut(), "one still shown goes on");
	gate.Tick(false, 2616);
	Check(!gate.Shut(), "until it is not");
	gate.Sent(3000, 0);
	gate.Tick(true, 3016);
	gate.Tick(false, 3032);
	Check(gate.Shut(), "nor is one whose length is not known");
	gate.Tick(true, 3000 + CastGate::UnseenMs);
	Check(gate.Shut(), "which lasts while the character shows it");
	gate.Tick(false, 3016 + CastGate::UnseenMs);
	Check(!gate.Shut(), "and no longer");
	gate.Sent(4000, 0);
	gate.Tick(false, 4000 + CastGate::UnseenMs - 1);
	Check(gate.Shut(), "and one never shown");
	gate.Tick(false, 4000 + CastGate::UnseenMs);
	Check(!gate.Shut(), "is waited for a moment");
}
}

int main() {
	Orders();
	WhetherTaken();
	Lengths();
	FallingMana();
	Gates();
	Passed();
}
