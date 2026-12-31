#include "waiting_order.h"
#include "test_support.h"
#include "warp_guard.h"

#include <initializer_list>

using namespace D2RAccess;
using Play::Command;
using Behind = WaitingOrder::Behind;
using Step = WaitingOrder::Step;
using Way = WaitingOrder::Way;

namespace {
using SkillPress::FreeMs;
using SkillPress::PairMs;
using SkillPress::WalkMs;

bool Waiting(const WaitingOrder& order) { return order.What() != Behind::Nothing; }
// That it is this one shows as it is dropped.
bool Waiting(WaitingOrder order, Command command) {
	const auto dropped = order.Drop();
	return dropped.behind == Behind::Cast && dropped.command == command;
}

// ---- behind the skill key tapped before it ----

constexpr uint64_t Pressed = 1000, Tick = 16, SlowTick = 143; // 60 updates a second, and 7

void WaitsForTheTap() {
	for (const Command order : {Command::Act, Command::ActInPlace, Command::WalkToTarget, Command::Explore}) {
		WaitingOrder turn;
		Check(turn.Look(order, {.ms = Pressed}).command == order, "with no tap before it an order goes at once");
		Check(turn.Look(order, {.ms = Pressed, .uncast = true, .later = true}).command == Command::None && Waiting(turn, order),
			"after a tap that has not cast it waits, both pressed in one update too");
		Check(turn.Look(Command::None, {.ms = Pressed + Tick, .uncast = true}).command == Command::None, "as long as that takes");
		const auto went = turn.Look(Command::None, {.ms = Pressed + 2 * Tick});
		Check(went.command == order && !went.drops && !Waiting(turn), "and goes once the tap has cast");
		Check(turn.Look(Command::None, {.ms = Pressed + 3 * Tick}).command == Command::None, "once");
	}
}

void NoLongerThanThat() {
	for (const uint64_t tick : {Tick, SlowTick}) {
		WaitingOrder turn;
		(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
		uint64_t ms = Pressed + tick;
		for (; ms < Pressed + FreeMs; ms += tick)
			Check(turn.Look(Command::None, {.ms = ms, .uncast = true}).command == Command::None, "while the character is hit the order could not go out either");
		const auto went = turn.Look(Command::None, {.ms = ms, .uncast = true});
		Check(went.command == Command::Act && went.drops, "one that is never free is not waited for longer than a cast waits");

		WaitingOrder stuck;
		(void)stuck.Look(Command::Act, {.ms = Pressed, .uncast = true});
		const auto at = stuck.Look(Command::None, {.ms = Pressed + tick, .uncast = true, .stuck = true});
		Check(at.command == Command::Act && at.drops, "a tap that can't cast gives way in the update that knows it");
	}
}

// SEEN: E at a Fallen eight steps off, J 127 ms later, F 125 ms after that. The tap was dropped without a word.
void WhileTheTapWalksUp() {
	const uint64_t tapped = Pressed - 252;
	WaitingOrder turn;
	Check(turn.Look(Command::Act, {.ms = Pressed, .uncast = true, .walks = true, .tapped = tapped}).command == Command::None && Waiting(turn, Command::Act),
		"pressed right after the tap, the order waits for its blow");
	uint64_t ms = Pressed;
	for (; ms < Pressed + 3000; ms += Tick)
		Check(turn.Look(Command::None, {.ms = ms, .uncast = true, .walks = true, .tapped = tapped}).command == Command::None, "for as long as the walk up takes");
	Check(turn.Look(Command::None, {.ms = ms, .uncast = true, .tapped = tapped}).command == Command::None, "and while the blow waits for the character");
	const auto went = turn.Look(Command::None, {.ms = ms + Tick, .tapped = tapped});
	Check(went.command == Command::Act && !went.drops, "then both are done, in their order");

	WaitingOrder endless;
	(void)endless.Look(Command::Act, {.ms = Pressed, .uncast = true, .walks = true, .tapped = tapped});
	const auto over = endless.Look(Command::None, {.ms = Pressed + WalkMs, .uncast = true, .walks = true, .tapped = tapped});
	Check(over.command == Command::Act && over.drops, "but not for ever");

	for (const uint64_t tick : {Tick, SlowTick}) {
		// The update before saw nothing, so the press came after it.
		const auto look = [tick](WaitingOrder& turn, uint64_t before) {
			(void)turn.Look(Command::None, {.ms = Pressed - tick, .uncast = true, .walks = true, .tapped = before});
			return turn.Look(Command::Act, {.ms = Pressed, .uncast = true, .walks = true, .tapped = before});
		};
		WaitingOrder pair;
		Check(look(pair, Pressed - tick - PairMs + 1).command == Command::None, "what may have been a pair is one");
		WaitingOrder mind;
		const auto changed = look(mind, Pressed - tick - PairMs);
		Check(changed.command == Command::Act && changed.drops, "pressed later it is a change of mind, which goes at once and says so");
	}
	WaitingOrder again;
	(void)again.Look(Command::Act, {.ms = Pressed, .uncast = true, .walks = true, .tapped = tapped});
	Check(again.Look(Command::Act, {.ms = Pressed + 200, .uncast = true, .walks = true, .tapped = tapped}).command == Command::None, "mashed, it waits on");
	(void)again.Look(Command::None, {.ms = Pressed + 200 + PairMs, .uncast = true, .walks = true, .tapped = tapped});
	const auto later = again.Look(Command::Act, {.ms = Pressed + 200 + PairMs + Tick, .uncast = true, .walks = true, .tapped = tapped});
	Check(later.command == Command::Act && later.drops && later.replaced.command == Command::Act, "asked for again after a while, it is wanted now");
}

void GettingAway() {
	WaitingOrder turn;
	const auto went = turn.Look(Command::Retreat, {.ms = Pressed, .uncast = true});
	Check(went.command == Command::Retreat && went.drops, "a retreat waits for no cast");
	(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
	const auto stop = turn.Look(Command::Stop, {.ms = Pressed + Tick, .uncast = true});
	Check(stop.command == Command::Stop && stop.replaced.command == Command::Act && !stop.drops && !Waiting(turn), "the stop key ends what waits, and sees to the tap itself");
}

void Replaced() {
	WaitingOrder turn;
	(void)turn.Look(Command::Act, {.ms = Pressed, .uncast = true});
	const auto second = turn.Look(Command::WalkToTarget, {.ms = Pressed + Tick, .uncast = true});
	Check(second.replaced.command == Command::Act && second.command == Command::None && Waiting(turn, Command::WalkToTarget), "a later order takes its place");
	Check(turn.Look(Command::TargetNext, {.ms = Pressed + 2 * Tick}).command == Command::TargetNext && Waiting(turn, Command::WalkToTarget), "a key that only names things does not");
	const auto skill = turn.Look(Command::None, {.ms = Pressed + 3 * Tick, .uncast = true, .later = true});
	Check(skill.replaced.command == Command::WalkToTarget && skill.command == Command::None && !Waiting(turn), "a skill key pressed after it does");
}

// ---- behind a change of area ----

constexpr uint64_t Session = 7;
constexpr int Catacombs = 35;
constexpr Way Settling{.session = Session, .level = Catacombs, .inPlay = true, .busy = true};

void KeepWay(WaitingOrder& order) {
	WaitingOrder::Order replaced;
	Check(order.WaitForWay(Session, Catacombs, replaced) && !replaced, "a way out used too soon waits");
}
Way With(Way look, auto change) { change(look); return look; }

void CarriedOut() {
	// As the guard itself counts, from half a second after the change of area.
	constexpr uint64_t Changed = 10'000, Asked = Changed + 500;
	WaitingOrder kept;
	Check(kept.LookAtWay(Settling) == Step::Wait && !Waiting(kept), "nothing pressed, nothing kept");
	KeepWay(kept);
	uint64_t went = 0;
	for (uint64_t now = Asked; now < Changed + 10'000 && !went; now += 16)
		if (kept.LookAtWay(With(Settling, [&](Way& look) { look.busy = WarpGuard::Busy(WarpGuard::Way::Stairs, now, 0, Changed); })) == Step::Go) went = now;
	Check(went >= Changed + WarpGuard::StairsSettleMs && went < Changed + WarpGuard::StairsSettleMs + 16, "it goes as soon as the guard is over, and not before");
	Check(!Waiting(kept) && kept.LookAtWay(With(Settling, [](Way& look) { look.busy = false; })) == Step::Wait, "once");
}

void EndedSooner() {
	const auto after = [](std::initializer_list<Way> looks) {
		WaitingOrder kept;
		KeepWay(kept);
		Step last = Step::Wait;
		for (const auto& look : looks) {
			Check(last == Step::Wait, "nothing comes after its end");
			last = kept.LookAtWay(look);
		}
		Check(Waiting(kept) == (last == Step::Wait), "an end is an end");
		return last;
	};
	const auto lost = With(Settling, [](Way& look) { look.lost = true; });
	const auto menu = With(Settling, [](Way& look) { look.inPlay = false; });
	const auto loading = With(menu, [](Way& look) { look.level = 0; });
	const auto elsewhere = With(Settling, [](Way& look) { look.level = Catacombs + 1; });
	Check(after({Settling, lost}) == Step::Gone, "a portal that closed");
	Check(after({Settling, elsewhere}) == Step::Left, "another area");
	Check(after({menu, loading, elsewhere}) == Step::Left, "also when the loading of it came first");
	Check(after({menu, menu}) == Step::Wait && after({menu, Settling}) == Step::TookOver, "a menu ends it, which shows only once it is shut");
	Check(after({With(Settling, [](Way& look) { look.session = Session + 1; })}) == Step::NoGame, "another game");
	WaitingOrder kept;
	KeepWay(kept);
	(void)kept.Drop();
	Check(kept.LookAtWay(With(Settling, [](Way& look) { look.busy = false; })) == Step::Wait, "replaced by a later order it never goes");
}

// ---- the two together ----

void OnlyOneWaits() {
	const auto open = With(Settling, [](Way& look) { look.busy = false; });
	{
		// A walk reached the way out while the tap before the order waits for its hand.
		WaitingOrder both;
		(void)both.Look(Command::Act, {.ms = Pressed, .uncast = true});
		WaitingOrder::Order replaced;
		Check(!both.WaitForWay(Session, Catacombs, replaced) && !replaced && Waiting(both, Command::Act), "when both want to wait the order pressed last does, not the walk's use");
		Check(both.LookAtWay(open) == Step::Wait && Waiting(both, Command::Act), "and no way out is taken for it");
		Check(both.Look(Command::None, {.ms = Pressed + Tick}).command == Command::Act && !Waiting(both), "it goes in its turn");
	}
	for (const bool uncast : {false, true}) {
		WaitingOrder both;
		KeepWay(both);
		const auto next = both.Look(Command::Act, {.ms = Pressed, .uncast = uncast});
		Check(next.replaced.behind == Behind::Way && next.command == (uncast ? Command::None : Command::Act), "a later order takes the place of the way out, waiting itself or not");
		Check(uncast ? Waiting(both, Command::Act) : !Waiting(both), "and only it is left");
		Check(both.LookAtWay(open) == Step::Wait, "the way out is not taken any more");
	}
	{
		WaitingOrder order;
		KeepWay(order);
		WaitingOrder::Order replaced;
		Check(order.WaitForWay(Session, Catacombs, replaced) && replaced.behind == Behind::Way && order.What() == Behind::Way, "another way out takes the first one's place");
		for (uint64_t ms = Pressed; ms < Pressed + 2 * WalkMs; ms += 500)
			Check(!order.Look(Command::None, {.ms = ms}).replaced && order.LookAtWay(Settling) == Step::Wait, "its wait has no limit but the guard's own");
		Check(order.Look(Command::TargetNext, {.ms = Pressed}).command == Command::TargetNext && Waiting(order), "a key that only names things leaves it");
		const auto later = order.Look(Command::TargetNext, {.ms = Pressed, .later = true});
		Check(later.replaced.behind == Behind::Way && later.command == Command::TargetNext && !Waiting(order), "a skill key or one that walks does not, whatever else was pressed with it");
	}
	{
		WaitingOrder order;
		KeepWay(order);
		const auto stop = order.Look(Command::Stop, {.ms = Pressed});
		Check(stop.command == Command::Stop && stop.replaced.behind == Behind::Way && !Waiting(order), "the stop key ends it");
	}
	{
		WaitingOrder order;
		(void)order.Look(Command::Act, {.ms = Pressed, .uncast = true});
		Check(order.Leave().command == Command::Act && !Waiting(order), "another level or a menu ends the wait for a cast");
		KeepWay(order);
		Check(!order.Leave() && order.What() == Behind::Way, "and not at once that for a way out, which knows its own ends");
	}
}
}

int main() {
	WaitsForTheTap();
	NoLongerThanThat();
	WhileTheTapWalksUp();
	GettingAway();
	Replaced();
	CarriedOut();
	EndedSooner();
	OnlyOneWaits();
	Passed();
}
