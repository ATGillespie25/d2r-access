#include "order_turn.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace OrderTurn;

namespace {
constexpr uint64_t Pressed = 1000, Step = 16;

void WaitsForTheTap() {
	for (const Command order : {Command::Act, Command::ActInPlace, Command::WalkToTarget, Command::Explore}) {
		Turn turn;
		Check(turn.Look(order, {.ms = Pressed}).command == order, "with no tap before it an order goes at once");
		Check(turn.Look(order, {.ms = Pressed, .uncast = true, .later = true}).command == Command::None && turn.Waiting() == order,
			"after a tap that has not cast it waits, both pressed in one update too");
		Check(turn.Look(Command::None, {.ms = Pressed + Step, .uncast = true}).command == Command::None, "as long as that takes");
		const auto went = turn.Look(Command::None, {.ms = Pressed + 2 * Step});
		Check(went.command == order && !went.drops && turn.Waiting() == Command::None, "and goes once the tap has cast");
		Check(turn.Look(Command::None, {.ms = Pressed + 3 * Step}).command == Command::None, "once");
	}
}

void NoLongerThanThat() {
	Turn turn;
	(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
	Check(turn.Look(Command::None, {.ms = Pressed + LongestMs - 1, .uncast = true}).command == Command::None, "it has not had its time");
	const auto went = turn.Look(Command::None, {.ms = Pressed + LongestMs, .uncast = true});
	Check(went.command == Command::Act && went.drops, "a tap that can't cast gives way to the order after it");
}

void GettingAway() {
	Turn turn;
	const auto went = turn.Look(Command::Retreat, {.ms = Pressed, .uncast = true});
	Check(went.command == Command::Retreat && went.drops, "a retreat waits for no cast");
	(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
	const auto stop = turn.Look(Command::Stop, {.ms = Pressed + Step, .uncast = true});
	Check(stop.command == Command::Stop && stop.replaced == Command::Act && !stop.drops && turn.Waiting() == Command::None, "the stop key ends what waits, and sees to the tap itself");
}

void Replaced() {
	Turn turn;
	(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
	const auto second = turn.Look(Command::WalkToTarget, {.ms = Pressed + Step, .uncast = true});
	Check(second.replaced == Command::Act && second.command == Command::None && turn.Waiting() == Command::WalkToTarget, "a later order takes its place");
	Check(turn.Look(Command::TargetNext, {.ms = Pressed + 2 * Step}).command == Command::TargetNext && turn.Waiting() == Command::WalkToTarget, "a key that only names things does not");
	const auto skill = turn.Look(Command::None, {.ms = Pressed + 3 * Step, .uncast = true, .later = true});
	Check(skill.replaced == Command::WalkToTarget && skill.command == Command::None && turn.Waiting() == Command::None, "a skill key pressed after it does");
}
}

int main() {
	WaitsForTheTap();
	NoLongerThanThat();
	GettingAway();
	Replaced();
	Passed();
}
