#include "quick_cast_keys.h"
#include "test_support.h"

#include <array>
#include <vector>

using namespace D2RAccess;
using namespace QuickCastKeys;
using Play::Command;
using Play::HeldPress;

namespace {
constexpr int Attack = 0, FireBolt = 36, FrozenArmor = 40, Telekinesis = 43, Teleport = 54, Blizzard = 59, RaiseSkeleton = 70, ClayGolem = 75,
	Prayer = 99, Zeal = 106, Leap = 132, Whirlwind = 151, TownPortal = 220;
constexpr Hands Own{Attack, Prayer}, Casting{Attack, FireBolt};

// The player's keys and the game's answers, one update of 16 ms after the other.
struct Played {
	Keys keys;
	Now now{.ms = 1000, .hands = Own, .still = true};
	std::array<bool, Play::SkillSlots> held{};
	std::vector<Told> told;

	void Press(int slot, int skill) {
		held[static_cast<size_t>(slot)] = true;
		keys.Press(slot, skill, now);
	}
	void Up(int slot) { held[static_cast<size_t>(slot)] = false; }
	void Run(uint64_t ms) {
		for (const uint64_t end = now.ms + ms; now.ms < end;) {
			now.ms += 16;
			for (const Told& one : keys.Tick(now, held)) told.push_back(one);
		}
	}
	void Body(bool acting, bool still) { now.acting = acting; now.still = still; }
	int Count(Event event, int slot = -1) const {
		int count = 0;
		for (const Told& one : told) count += one.event == event && (slot < 0 || one.slot == slot);
		return count;
	}
};

void Routes() {
	const HeldPress plain{.command = Command::Skill1};
	Check(Choose(FireBolt, plain).quick && Choose(FireBolt, plain).enemy, "a spell at an enemy is the game's");
	Check(Choose(Zeal, plain).enemy && Choose(Blizzard, plain).enemy && Choose(Whirlwind, plain).enemy, "so are a blow, a ground skill and a whirl without a direction");
	Check(Choose(FrozenArmor, plain).quick && !Choose(FrozenArmor, plain).enemy, "a buff is the game's and aims at nobody");
	for (const int skill : {SkillCastPlan::NoSkill, Prayer, RaiseSkeleton, Teleport, Leap, TownPortal, ClayGolem, Telekinesis})
		Check(!Choose(skill, plain).quick && *Choose(skill, plain).why, "auras, corpses, bare ground and targets of their own stay with the mod, and why is known");
	Check(!Choose(FireBolt, {.command = Command::Skill1, .away = true}).quick && !Choose(Whirlwind, {.command = Command::Skill1, .arrow = {1, 0}}).quick
		&& !Choose(FireBolt, {.command = Command::Skill1, .inPlace = true}).quick, "so does any press with S, an arrow or Shift");
}

void Tap() {
	Played p;
	p.Press(2, FireBolt);
	p.Up(2);
	p.Run(48);
	Check(p.keys.Down() && p.told.empty(), "a tap over between two updates is still held for a moment");
	p.now.hands = Casting;
	p.Body(true, false);
	p.Run(80);
	Check(p.Count(Event::Began) == 1 && p.Count(Event::Release, 2) == 1 && !p.keys.Down(), "then the game hears of its release, once");
	Check(p.keys.Busy(), "nothing else selects a skill before the hands are back");
	p.Run(200);
	p.now.hands = Own;
	p.Run(16);
	Check(p.Count(Event::Back) == 1 && p.told.back().ms >= 200 && !p.keys.Busy(), "the hands are back, and how long it took is told");
	p.Body(false, true);
	p.Run(3000);
	Check(p.told.size() == 3, "and nothing more is said of it");
}

void Restoring() {
	Played p;
	p.Press(0, FireBolt);
	p.Run(32);
	p.now.hands = Casting;
	p.Up(0);
	p.Run(SettleMs + 200);
	Check(p.Count(Event::Kept) == 1 && p.Count(Event::Back) == 0 && !p.keys.Busy(), "hands that stay with the skill are told of");
	Played same;
	same.Press(0, FireBolt);
	same.Up(0);
	same.Body(true, false);
	same.Run(400);
	Check(same.keys.Busy(), "hands not yet seen to change may still do so");
	same.Run(SettleMs);
	Check(same.Count(Event::Unchanged) == 1 && same.Count(Event::Back) == 0, "hands that never changed are not called back");
}

void Refusals() {
	Played p;
	p.Press(0, FireBolt);
	p.Run(DryMs + 32);
	Check(p.Count(Event::Refused) == 1 && p.Count(Event::Release) == 1 && p.told.front().event == Event::Release, "a held key that casts nothing is released and refused");
	p.Run(3000);
	Check(p.Count(Event::Refused) == 1, "once");

	Played walk;
	walk.Press(0, Zeal);
	walk.Up(0);
	walk.Body(false, false);
	walk.Run(4000);
	Check(walk.Count(Event::Refused) == 0 && !walk.keys.Busy(), "walking up is no refusal, and keeps nobody waiting once the key is up");
	walk.Body(true, false);
	walk.Run(16);
	Check(walk.Count(Event::Began) == 1 && walk.told.back().ms >= 4000, "the cast at the end of the walk is seen");
	Played lost;
	lost.Press(0, Zeal);
	lost.Up(0);
	lost.Body(false, false);
	lost.Run(WatchMs + 32);
	Check(lost.Count(Event::Refused) == 1, "a walk that never ends in one is a refusal");
	Played taken;
	taken.Press(0, Zeal);
	taken.Up(0);
	taken.now.ours = false;
	taken.Run(WatchMs);
	Check(taken.Count(Event::Refused) == 0, "what the player does instead is none");

	Played dry;
	dry.Press(0, FireBolt);
	dry.Body(true, false);
	dry.Run(3000);
	dry.Body(false, true);
	dry.Run(DryMs / 2);
	dry.Body(true, false);
	dry.Run(300);
	Check(dry.Count(Event::Refused) == 0 && dry.keys.Down(), "a hold goes on through the moments between two casts");
	dry.Body(false, true);
	dry.Run(5000);
	Check(dry.Count(Event::Refused) == 0 && dry.keys.Down(), "and a key held on after its cast is no refusal: the game casts once for it");
}

// The character shows a cast for one update of the many it takes, or for none.
void Signs() {
	Played counted;
	counted.Press(0, FireBolt);
	counted.Run(16);
	++counted.now.casts;
	counted.Run(5000);
	Check(counted.Count(Event::Began) == 1 && counted.Count(Event::Refused) == 0, "an order the game took is a cast, though none shows");
	Played paid;
	paid.Press(0, FireBolt);
	paid.Up(0);
	paid.Run(300);
	paid.now.paid = true;
	paid.Run(3000);
	Check(paid.Count(Event::Began) == 1 && paid.Count(Event::Refused) == 0, "so is mana that falls");
	Played gone;
	gone.Press(0, FireBolt);
	gone.Up(0);
	gone.Run(300);
	gone.now.gone = true;
	gone.Run(3000);
	Check(gone.Count(Event::Missed) == 1 && gone.Count(Event::Refused) == 0 && !gone.keys.Watching(), "an enemy that is dead ends the wait quietly");
	Played early;
	early.Press(0, FireBolt);
	early.now.gone = true;
	early.Run(LeastHoldMs - 20);
	Check(early.keys.Down() && early.told.empty(), "but no key is let go of too soon for the game");
	early.Run(64);
	Check(early.Count(Event::Release) == 1 && early.Count(Event::Missed) == 1, "and each ends once");
}

void Waits() {
	const HeldPress q{.command = Command::Skill1}, r{.command = Command::Skill2};
	Line line;
	Check(!line.Waiting() && !line.Next(true, 1000), "nothing waits");
	line.Wait(q, 1000);
	Check(line.Waiting() && !line.Next(false, 1300), "a press made under a blow waits");
	const auto now = line.Next(true, 1400);
	Check(now && now->command == q.command && !line.Waiting(), "and goes once the character is free");
	line.Wait(q, 2000);
	line.Wait(r, 2500);
	const auto last = line.Next(true, 2600);
	Check(last && last->command == r.command && !line.Next(true, 2700), "of two that wait the last one goes");
	line.Wait(q, 3000);
	line.Wait(r, 4500);
	Check(!line.Next(false, 3000 + SkillPress::FreeMs - 1) && line.Next(false, 3000 + SkillPress::FreeMs), "and blow upon blow holds it up no longer than this");
	line.Wait(q, 9000);
	line.Clear();
	Check(!line.Next(true, 9100), "a key that walks takes it back");
}

void Two() {
	Played p;
	p.Press(0, FireBolt);
	p.now.hands = Casting;
	p.Run(48);
	p.Press(1, FrozenArmor);
	p.Up(0);
	p.Run(160);
	Check(p.Count(Event::Release, 0) == 1 && p.keys.Down(1) && !p.keys.Down(0), "each key is released by itself");
	p.Up(1);
	p.Run(16);
	Check(p.Count(Event::Back) == 0 && p.keys.Busy(), "the second key's hands are measured");
	p.now.hands = Own;
	p.Run(16);
	Check(p.Count(Event::Back) == 1, "against what they held before the first");

	Played stale;
	stale.Body(true, false);
	stale.Press(0, FireBolt);
	stale.Run(200);
	Check(stale.Count(Event::Began) == 0, "the end of an earlier cast is not this one's beginning");
	++stale.now.casts;
	stale.Run(16);
	Check(stale.Count(Event::Began) == 1, "a skill command of the game's is, when the one runs into the other");
}

void Rolled() {
	Played p;
	p.Press(0, FireBolt);
	p.now.hands = Casting;
	p.Run(48);
	p.keys.Up(0, p.now);
	Check(!p.keys.Down() && p.keys.Busy(), "a key taken up for the next one still has a hand to give back");
	p.Press(1, FrozenArmor);
	p.Run(160);
	Check(p.Count(Event::Release, 0) == 0 && p.keys.Down(1), "and is not told of again");
	p.Up(1);
	p.now.hands = Own;
	p.Run(160);
	Check(p.Count(Event::Back) == 1, "the hand is measured against what it held before both");
}

void WalkUp() {
	Played p;
	p.Press(0, FireBolt);
	p.now.hands = Casting;
	p.Run(48);
	p.Up(0);
	p.Body(false, false);
	p.Run(3000);
	Check(p.Count(Event::Release, 0) == 1 && p.Count(Event::Kept) == 0 && p.keys.Busy(), "tapped at a far enemy the skill stays in the hand for the walk");
	p.Body(true, false);
	p.Run(300);
	p.Body(false, true);
	p.now.hands = Own;
	p.Run(32);
	Check(p.Count(Event::Began) == 1 && p.Count(Event::Back) == 1, "and is out of it after the blow");
}

void Lets() {
	Played p;
	p.Press(0, FireBolt);
	p.Press(3, Zeal);
	Check(p.keys.LetGo() && !p.keys.LetGo(), "ending the keys is told of once");
	p.Run(160);
	Check(p.Count(Event::Release) == 2 && !p.keys.Down(), "a menu or a key that walks ends them all, though they are held on");
	p.Press(0, FireBolt);
	p.Run(160);
	Check(p.keys.Down(0), "and the next press is a new one");
}

void Commands() {
	CommandTrace trace;
	Check(!trace.Due(0x01, 5, 5, 1000) && !trace.Due(0x03, 5, 6, 1000) && !trace.Due(0x42, 1, 0, 1000), "walking to a place is not logged");
	Check(trace.Due(0x0D, 1, 15, 1000) && !trace.Due(0x0D, 1, 15, 1100) && trace.Due(0x0D, 1, 15, 1250), "the same cast again is, but not every frame");
	Check(trace.Due(0x0D, 1, 16, 1260) && trace.Due(0x41, 2, 16, 1261), "another target or command always is");
	Check(IsCast(0x05) && IsCast(0x0D) && IsCast(0x11) && !IsCast(0x02) && !IsCast(0x16) && !IsCast(0x41), "skills are told from uses");
}
}

int main() {
	Routes();
	Tap();
	Restoring();
	Refusals();
	Signs();
	Waits();
	Two();
	Rolled();
	WalkUp();
	Lets();
	Commands();
	Passed();
}
