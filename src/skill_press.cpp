#include "skill_press.h"

#include "skill_facts.h"

#include <format>
#include <utility>

namespace D2RAccess::SkillPress {
using SkillCastPlan::NoSkill;

namespace {
const char* Name(Hand hand) { return hand == Hand::Left ? "left" : "right"; }
}

void Presses::Look(const Now& now, const Play::Requests& requests) {
	took_ = now.taken != now_.taken;
	last_ = std::exchange(now_, now).ms;
	restore_.See(now.ms, now.secondSet, now.hands);
	for (int slot = 0; slot < Play::SkillSlots; ++slot) turns_.Look(slot, requests.Held(Play::SkillOf(slot)));
}

// `ours`: by the press under way. The act key's blow is no skill key's.
void Presses::Given(Game& game, bool ours) {
	gate_.Sent(game.SentAt(), game.CastMs());
	if (!ours) return;
	game.Counted();
	++press_.given;
	press_.sent = now_.ms;
}

// The key has done its work; held on, it does nothing more.
void Presses::Finish() {
	plan_.Cancel();
	if (phase_ != Phase::Idle) turns_.Done(press_.slot);
	phase_ = Phase::Idle;
}

void Presses::Refuse(Game& game, int skill, const char* why) {
	game.Note(std::format("slot={} skill={} refused: {}", press_.slot, skill, why));
	game.Say(Word::Refused, skill);
	Finish();
}

// While the first walks up, a key pressed some time after the last is a change of mind, and not the next in a row. The same
// key at the same enemy is only pressed again. `before`: the update that found the last press. This one came after the
// update before this, and what a slow update hides counts for a pair.
bool Presses::Rethought(Game& game, const Play::HeldPress& key, uint64_t before) const {
	return Walks(game) && last_ >= before + PairMs && !(key.command == press_.key.command && game.SameEnemy());
}

// Whether what the game has shown leaves the press under way nothing to cast with or at. While the character is only hit or in
// a blow it is no: another key could not go out either.
bool Presses::CantCast(Game& game) const {
	if (phase_ == Phase::Selecting) return press_.overdue;
	return phase_ == Phase::Fighting && game.Has() == Mover::Fight && game.Stuck();
}

// The player hears that a skill they asked for is not to be cast, by the name of the one that is. A key still held has its turn later.
void Presses::Instead(Game& game, const Play::Requests& requests, const Play::HeldPress& dropped, const Play::HeldPress& key) {
	if (dropped.command == key.command) return;
	game.Note(std::format("slot={} gives way to slot {}", Play::SkillSlot(dropped.command), Play::SkillSlot(key.command)));
	const int skill = game.SkillIn(Play::SkillSlot(key.command));
	if (!requests.Held(dropped.command) && skill != NoSkill && !SkillFacts::IsAura(skill)) game.Say(Word::Instead, skill);
}

// Two keys tapped quickly are two casts, in their order. A press with a direction is an escape, and waits only behind
// itself: mashed, it must not begin anew each time.
void Presses::Pressed(Game& game, const Play::Requests& requests, const Play::HeldPress& key) {
	++pressed_;
	const uint64_t before = std::exchange(pressedAt_, now_.ms);
	const bool again = press_.key.command == key.command && press_.key.Pointed();
	if (Uncast() && (!key.Pointed() || again)) {
		const bool rethought = Rethought(game, key, before);
		if (waiting_ && waiting_->key.command != key.command) Instead(game, requests, waiting_->key, key);
		else if (rethought) Instead(game, requests, press_.key, key);
		if (rethought) Start(game, key, now_.ms, false);
		else waiting_ = Waiting{key, now_.ms, now_.ms};
		return;
	}
	if (Uncast()) game.Note(std::format("slot={} gives way to an escape by slot {}", press_.slot, Play::SkillSlot(key.command)));
	Start(game, key, now_.ms, false);
}

void Presses::NextInLine(Game& game, const Play::Requests& requests) {
	if (!waiting_) return;
	if (Walks(game)) {
		waiting_->since = now_.ms;
		if (now_.ms - waiting_->pressed < WalkMs) return;
		Instead(game, requests, press_.key, waiting_->key);
	} else if (Uncast()) {
		if (!CantCast(game) && now_.ms - waiting_->since < FreeMs) return;
		// One still held has its turn later.
		if (!requests.Held(press_.key.command)) Refuse(game, game.SkillIn(press_.slot), "it had not cast when the next was due");
	}
	const Waiting next = *waiting_;
	// Behind one that has cast its turn comes now, however long that took.
	Start(game, next.key, press_.given ? now_.ms : next.since, false);
}

void Presses::Start(Game& game, const Play::HeldPress& key, uint64_t since, bool resumed) {
	waiting_.reset();
	// Whatever a key before it had going must not go on with a hand that is about to change.
	if (game.Has() == Mover::Fight || game.Has() == Mover::ActBlow) game.EndFight("another skill key", true);
	press_ = {.key = key, .slot = Play::SkillSlot(key.command), .resumed = resumed, .since = since};
	if (!resumed) turns_.Pressed(press_.slot);
	cut_ = false;
	phase_ = Phase::Selecting;
	plan_.Begin(now_.ms);
}

void Presses::Select(Game& game) {
	const auto answer = plan_.Tick(now_.ms, game.SkillIn(press_.slot), now_.hands, restore_.Unanswered());
	using SkillCastPlan::Step;
	switch (answer.step) {
	case Step::Idle: return;
	case Step::Wait: press_.overdue = !restore_.Unanswered(); return;
	case Step::Empty:
		game.Say(Word::Empty, NoSkill);
		Finish();
		return;
	case Step::Select:
		if (!game.CanSelect()) {
			game.Say(Word::NotTaken, answer.skill);
			Finish();
			return;
		}
		restore_.Asked(now_.ms, now_.secondSet, now_.hands, answer.skill);
		if (!game.Select(press_.slot)) {
			restore_.Unsent();
			Refuse(game, answer.skill, "the game did not take the slot");
		}
		return;
	case Step::Refused: Refuse(game, answer.skill, "no hand holds it"); return;
	case Step::Ready: break;
	}
	game.Note(std::format("slot={} skill={} hand={} selected={:d} waited={}ms in_place={:d}", press_.slot, answer.skill, Name(answer.hand),
		answer.selected, answer.waited, press_.key.inPlace));
	press_.skill = answer.skill;
	press_.hand = answer.hand;
	phase_ = Phase::Waiting;
}

// Whether the hand still holds the skill. If not it is asked for once more: another skill must not go off.
bool Presses::Holds(Game& game) {
	if (SkillFacts::Same(now_.hands.Of(press_.hand), press_.skill)) return true;
	if (game.Has() == Mover::Fight) game.EndFight("the hand changed", true);
	if (std::exchange(press_.again, true)) {
		Refuse(game, press_.skill, "the hand changed again");
		return false;
	}
	game.Note(std::format("slot={}: the hand holds {} instead of {}; asked for again", press_.slot, now_.hands.Of(press_.hand), press_.skill));
	press_.overdue = false;
	phase_ = Phase::Selecting;
	plan_.Begin(now_.ms);
	return false;
}

// The direction goes with the press: it is the one held last, and one let go before the cast goes out still counts.
void Presses::Point(const Play::Requests& requests) {
	const Play::HeldPress held{.away = requests.Held(Play::Command::Away), .arrow = now_.heading};
	press_.turned = press_.key.Pointed() && !held.Pointed();
	if (!held.Pointed()) return;
	press_.key.away = held.away;
	press_.key.arrow = held.arrow;
}

// Held on after its direction came up, a hop must neither go on that way unasked nor turn to the target.
bool Presses::LostItsWay() const {
	return press_.turned && (press_.cast || press_.resumed) && SkillFacts::GoesAWay(press_.skill);
}

// Out of mana, say: repeats go out and the character only stands there. Of the first cast ActWatch tells, and of every
// hop, by where it landed.
bool Presses::RunsDry() {
	if (now_.acting || took_ || !now_.counted) press_.dry = 0;
	else if (now_.still && press_.given > 1 && now_.ms - press_.sent < SentMs) press_.dry += now_.ms - last_;
	return press_.dry >= DryMs;
}

void Presses::Give(Game& game, const Play::Requests& requests, bool first) {
	if (first) press_.refusals = game.Refusals(); // one that came since the key went down was of a cast before it
	const Went went = game.Give({.skill = press_.skill, .hand = press_.hand, .inPlace = press_.key.inPlace, .first = first,
		.away = press_.key.away, .arrow = press_.key.arrow});
	press_.cast = true;
	if (went == Went::Fights) { phase_ = Phase::Fighting; return; }
	if (went != Went::Nowhere) Given(game, true);
	if (went != Went::Again || !requests.Held(press_.key.command)) { Finish(); return; }
	phase_ = Phase::Repeating;
	press_.next = now_.ms + RepeatMs;
}

void Presses::GiveBack(Game& game, bool may) {
	mayRestore_ = may && !now_.dead;
	if (restore_.Idle()) return;
	HandRestore::Look look{.now = now_.ms, .hands = now_.hands, .secondSet = now_.secondSet, .may = may && !now_.dead && !gate_.Shut(), .acting = now_.acting};
	for (int slot = 0; slot < static_cast<int>(look.slots.size()); ++slot)
		if (const int skill = game.SkillIn(slot); skill != NoSkill) look.slots[static_cast<size_t>(slot)] = {skill, game.SlotHand(slot)};
	look.bySkill = game.CanHold();
	const auto answer = restore_.Tick(look);
	switch (answer.step) {
	case HandRestore::Step::None: break;
	case HandRestore::Step::Select: {
		const bool taken = game.CanSelect() && game.Select(answer.slot);
		if (!taken) restore_.Unsent();
		game.Note(std::format("giving the {} hand back skill {} by slot {}: taken={:d}", Name(answer.hand), answer.skill, answer.slot, taken));
		break;
	}
	case HandRestore::Step::Skill: {
		const bool taken = game.Hold(answer.hand, answer.skill);
		if (!taken) restore_.Unsent();
		game.Note(std::format("giving the {} hand back skill {} by itself: taken={:d}", Name(answer.hand), answer.skill, taken));
		break;
	}
	case HandRestore::Step::Back: game.Note(std::format("the {} hand holds {} again", Name(answer.hand), answer.skill)); break;
	case HandRestore::Step::Kept: game.Note(std::format("the {} hand was given {} by the player", Name(answer.hand), answer.skill)); break;
	case HandRestore::Step::Lost:
		game.Note(std::format("skill {} could not be given back to the {} hand", answer.skill, Name(answer.hand)));
		game.SayLost(answer.hand, answer.skill, now_.hands.Of(answer.hand));
		break;
	}
}

void Presses::Step(Game& game, const Play::Requests& requests) {
	const bool held = requests.Held(press_.key.command);
	Point(requests);
	switch (phase_) {
	case Phase::Idle: return;
	case Phase::Selecting:
		Select(game);
		if (phase_ != Phase::Waiting) return;
		[[fallthrough]];
	case Phase::Waiting:
		if (SkillFacts::IsAura(press_.skill)) {
			// It is what the player wants there from now on. A key held till its turn came again has not been answered yet.
			restore_.Keep(now_.secondSet, press_.hand);
			game.Say(Word::Aura, press_.skill);
			Finish();
			return;
		}
		if (LostItsWay()) { Finish(); return; }
		if (!Holds(game)) return;
		// A fight waits for the character by itself, while it walks up.
		if (gate_.Shut() || (now_.busy && !SkillFacts::Fights(press_.skill))) {
			if (now_.ms - press_.since >= FreeMs) Refuse(game, press_.skill, "the character was never free");
			return;
		}
		Give(game, requests, true);
		return;
	case Phase::Fighting:
		if (game.Has() != Mover::Fight) {
			// A key that walks gives the character back when it comes up; anything else has ended this.
			const auto last = requests.Latest();
			if (last && Play::SkillSlot(last->command) < 0) { phase_ = Phase::Idle; cut_ = true; }
			else Finish();
			return;
		}
		if (!Holds(game)) return;
		if (const bool told = game.Refusals() != press_.refusals; told || RunsDry()) {
			game.EndFight("no blow shows", true);
			if (told) Finish();
			else Refuse(game, press_.skill, "no repeat of it shows");
			return;
		}
		if (!held) game.Release();
		if (game.Has() != Mover::Fight) Finish();
		return;
	case Phase::Repeating:
		if (const Mover has = game.Has(); has != Mover::Nobody && has != Mover::Steering) { Finish(); return; }
		if (!held || LostItsWay() || game.Refusals() != press_.refusals) { Finish(); return; }
		if (!SkillFacts::GoesAWay(press_.skill) && RunsDry()) { Refuse(game, press_.skill, "no repeat of it shows"); return; }
		if (now_.ms < press_.next || gate_.Shut() || now_.busy || !Holds(game)) return;
		Give(game, requests, false);
		return;
	}
}

void Presses::Drop() {
	plan_.Cancel();
	phase_ = Phase::Idle;
	turns_.Drop();
	waiting_.reset();
	cut_ = false;
}

void Presses::Tick(Game& game, const Now& now, Play::Requests& requests, int tried) {
	listed_.reset();
	Look(now, requests);
	const uint64_t strikes = game.Strikes();
	if (std::exchange(seen_, strikes).value_or(strikes) != strikes) Given(game, phase_ == Phase::Fighting);
	gate_.Tick(now.acting, now.ms);
	if (now.dead) {
		// A key held through a death must not begin a fight after it.
		if (game.Has() == Mover::Fight || game.Has() == Mover::ActBlow) game.EndFight("the player died", false);
		bool pressed = false;
		while (requests.TakeBegun(Play::SkillHolds)) pressed = true;
		if (pressed) game.Say(Word::Dead, NoSkill);
		if (const int slot = Pending(); slot >= 0) game.Note(std::format("slot={} is not cast: the player died", slot));
		Drop();
		GiveBack(game, false);
		return;
	}
	if (game.GaveBack()) cut_ = false;
	while (const auto begun = requests.TakeBegun(Play::SkillHolds)) Pressed(game, requests, *begun);
	if (tried >= 0) Pressed(game, requests, {.command = Play::SkillOf(tried)});
	NextInLine(game, requests);
	if (phase_ == Phase::Idle && !gate_.Shut() && !cut_) {
		// The key pressed before the one that came up has the character again.
		if (const auto next = turns_.Next(requests.Latest())) Start(game, *next, now.ms, true);
	}
	Step(game, requests);
	walks_ = Walks(game);
	stuck_ = CantCast(game);
	GiveBack(game, phase_ == Phase::Idle);
}

void Presses::Rest(Game& game, const Now& now, Play::Requests& requests, std::optional<Hand> listed) {
	Look(now, requests);
	// The player takes the hand in charge whose skills they have opened. Once: a skill of ours that comes into it
	// after that is none they chose.
	if (listed != std::exchange(listed_, listed) && listed) restore_.Keep(now.secondSet, *listed);
	GiveBack(game, false);
}
}
