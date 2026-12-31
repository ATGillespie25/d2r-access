#include "skill_press_game.h"

// One key behind another: what a second press waits for, at 60 updates a second and at 7.
namespace {
using Words = std::vector<std::string>;
constexpr uint64_t Steps[] = {Step, SlowStep};
constexpr uint64_t CastMs = 520;

void OnePressWaitsForNothing() {
	for (const uint64_t step : Steps) for (const Command key : {Command::Skill1, Command::Skill2}) {
		Played game;
		game.step = step;
		game.local = true;
		const int skill = game.SkillIn(Play::SkillSlot(key));
		game.server.right = game.client.right = skill;
		game.Strike(key);
		game.Update();
		Check(game.casts.size() == 1, "with its skill in the hand a press casts in the update that takes it");
		Check(game.Settled(), "fixture: over");
		game.server.right = game.client.right = Prayer;
		game.Strike(key);
		game.Update();
		Check(game.casts.size() == 1, "with another there the hand is asked for in that update");
		game.Update();
		Check(game.casts.size() == 2, "and it casts in the next");
	}
}

// Two keys `apart`, the first at every moment between two updates.
template <class Judge> void Pressed(uint64_t step, uint64_t apart, Judge judge) {
	for (uint64_t at = 0; at < step; at += 11) {
		Played game;
		game.step = step;
		game.castMs = CastMs;
		game.far = 3000;
		const uint64_t first = game.ms + at;
		game.Until(first);
		game.Strike(Command::Skill1);
		game.Until(first + apart);
		game.Strike(Command::Skill2);
		judge(game, first + apart);
	}
}

void PairOrChangeOfMind() {
	for (const uint64_t step : Steps) {
		for (const uint64_t apart : {30, 100, 200, 240}) Pressed(step, apart, [](Played& game, uint64_t) {
			Check(game.Settled() && game.casts.size() == 2 && game.casts[0].skill == FireBolt && game.casts[1].skill == FrozenArmor && game.said.empty(),
				"two keys a hand plays as a pair are both cast, whatever the updates make of the time between them");
		});
		// How far apart they were is known to one update on either side.
		for (const uint64_t more : {20, 150, 400}) Pressed(step, 250 + 2 * step + more, [step](Played& game, uint64_t pressed) {
			while (game.casts.empty() && game.ms < pressed + 3000) game.Update();
			Check(!game.casts.empty() && game.casts[0].skill == FrozenArmor && game.ms <= pressed + 100 + 3 * step, "a later one is a change of mind, and goes at once");
			Check(game.Settled() && game.casts.size() == 1 && game.said == Words{"Instead 40"}, "in the place of the first");
		});
	}
}

// The character is hit or in a blow: neither could go out, so there is nothing to win by dropping the first.
void BehindOneThatIsHit() {
	for (const uint64_t step : Steps) for (const uint64_t hurt : {300, 700, 1500, 1900}) for (const Command first : {Command::Skill1, Command::Skill2}) {
		Played game;
		game.step = step;
		game.castMs = CastMs;
		game.hurtTill = game.ms + hurt;
		const uint64_t free = game.hurtTill;
		game.Strike(first);
		game.Run(50);
		game.Strike(Command::Skill6);
		Check(game.Settled() && game.casts.size() == 2 && game.said.empty(), "both are cast once the character can, however long that takes");
		Check(game.casts[0].skill == game.SkillIn(Play::SkillSlot(first)) && game.casts[1].skill == CorpseExplosion, "in their order");
		Check(game.castAt[0] <= free + step, "the first in the update that finds it free");
		Check(game.castAt[1] <= game.castAt[0] + CastMs + CastGate::GrainMs + 2 * step, "the second as soon as that cast is over");
	}
	for (const uint64_t step : Steps) for (const Command first : {Command::Skill1, Command::Skill2}) {
		Played game;
		game.step = step;
		game.hurtTill = game.ms + 60000;
		game.Press(first);
		game.Run(50);
		game.Strike(Command::Skill6);
		game.Run(2 * FreeMs);
		Check(game.casts.empty() && game.said.back() == "Refused 74", "a second is told of when it can't be cast, though the first is held on");
	}
}

// How long a refused hand is waited for goes by how long the last ones took to come.
void BehindOneWhoseHandDoesNotCome() {
	for (const uint64_t step : Steps) for (const uint64_t delay : {30, 100}) for (const bool held : {false, true}) {
		Played game;
		game.step = step;
		game.delay = delay;
		game.Tap(Command::Skill1);
		Check(game.Settled(), "fixture: the game has answered before");
		const uint64_t answer = (delay + step - 1) / step * step;
		game.castAt.clear();
		game.casts.clear();
		game.refuses.assign(game.selects + 1, false);
		game.refuses.back() = true;
		const uint64_t pressed = game.ms;
		game.Press(Command::Skill1);
		if (!held) game.requests.Up(Command::Skill1);
		game.Run(50);
		game.Strike(Command::Skill2);
		while (game.casts.empty() && game.ms < pressed + 3000) game.Update();
		Check(!game.casts.empty() && game.casts[0].skill == FrozenArmor, "the second goes out");
		Check(held ? game.said.empty() : game.said == Words{"Refused 36"}, "and the first is told of, unless its key is held and has its turn later");
		const uint64_t overdue = std::min(std::max(HandRestore::FastestMs, 3 * answer), SkillCastPlan::HandMs);
		Check(game.castAt[0] <= pressed + overdue + answer + 5 * step, "once the answer is overdue, which a fast connection shows soon");
	}
	for (const uint64_t step : Steps) {
		// F waits behind the tap, and asks this at every update (waiting_order.h).
		Played game;
		game.step = step;
		game.delay = 30;
		game.Tap(Command::Skill1);
		Check(game.Settled(), "fixture: the game has answered before");
		game.refuses.assign(game.selects + 1, false);
		game.refuses.back() = true;
		const uint64_t pressed = game.ms;
		game.Strike(Command::Skill1);
		game.Update();
		Check(!game.presses.Stuck(), "a hand just asked for may still come");
		while (!game.presses.HandOverdue() && game.ms < pressed + 3000) game.Update();
		Check(game.presses.Stuck() && game.ms <= pressed + std::max(HandRestore::FastestMs, 3 * step) + 3 * step, "and is known to be overdue as soon for an order");
	}
	for (const uint64_t step : Steps) for (const uint64_t delay : {100, 300}) {
		Played game;
		game.step = step;
		game.delay = delay;
		game.Strike(Command::Skill1);
		game.Run(50);
		game.Strike(Command::Skill2);
		Check(game.Settled() && game.casts.size() == 2 && game.said.empty(), "a hand that is only slow is waited for");
	}
}

// Held at an enemy that can't be reached, or at none: the fight stands there, and does nothing until something changes.
void BehindOneWithNothingToDo() {
	for (const uint64_t step : Steps) {
		Played game;
		game.step = step;
		game.helpless = true;
		game.Press(Command::Skill1);
		game.Run(1000);
		Check(game.presses.Stuck() && !game.presses.HandOverdue(), "an order after it need not wait either");
		const uint64_t pressed = game.ms;
		game.Strike(Command::Skill2);
		while (game.casts.empty() && game.ms < pressed + 3000) game.Update();
		Check(game.casts[0].skill == FrozenArmor && game.ms <= pressed + game.delay + 3 * step, "the second doesn't wait for it");
		Check(game.said.empty(), "and the first is held on, so nothing is said of it");
	}
}
}

int main() {
	OnePressWaitsForNothing();
	PairOrChangeOfMind();
	BehindOneThatIsHit();
	BehindOneWhoseHandDoesNotCome();
	BehindOneWithNothingToDo();
	Passed();
}
