#include "ground_item_layout.h"
#include "steer_hold.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::SteerHold;
using Do = Turn::Do;
using Step = SteerKeys::Arrival::Step;

namespace {
Entity Thing(uint32_t id, EntityRadar::Kind kind = EntityRadar::Kind::Enemy, Position at = {100, 100}) {
	Entity entity;
	entity.kind = kind;
	entity.unit = kind == EntityRadar::Kind::Enemy ? 1 : 2;
	entity.id = id;
	entity.position = at;
	return entity;
}

// The keyboard's update round the hold: the keys, what else has the character, and what the service does
// with the answer.
struct Play {
	Hold hold;
	Keys down, before;
	Now now{.session = 1, .level = 2};
	int halts = 0, steps = 0, ended = 0;
	bool fightHeld = false;

	Turn Update() {
		const Keys pressed{.arrows = down.arrows && !before.arrows, .toward = down.toward && !before.toward, .away = down.away && !before.away};
		before = down;
		const bool arrows = hold.Update(down, pressed) == Key::Arrows;
		const auto turn = arrows ? hold.Arrows(now) : Arrow::Wait;
		if (hold.GaveBack() && fightHeld) now.owner = Owner::Fight;
		if (turn == Arrow::TakeOver) { // "arrow key", with a stop for W and S
			++(now.owner == Owner::Hold ? halts : ended);
			now.owner = Owner::Nobody;
		}
		if (turn != Arrow::Wait) { ++steps; now.owes = false; }
		const Turn taken = hold.Take(now);
		if (taken.what == Do::LetGo) { now.owner = Owner::Nobody; halts += hold.Stand(); }
		if (taken.what == Do::Take) now.owner = Owner::Hold;
		return taken;
	}
	// A key that gives an order: F, Shift+Home or Ctrl+R.
	void Order() { hold.Order(); now.owner = Owner::Other; }
	Turn Press(bool Keys::* key) { down.*key = true; return Update(); }
	Turn Release(bool Keys::* key) { down.*key = false; return Update(); }
	Turn Begins(Owner owner) { now.owner = owner; return Update(); }
};

void WhoHasIt() {
	{
		Play play;
		const Turn first = play.Press(&Keys::away);
		Check(first.what == Do::Take && first.pressed && first.begin && play.hold.Doing() == Key::Away, "a key pressed has the character");
		Check(play.Update().what == Do::Nothing, "and keeps it");
		play.hold.Ordered();
		Check(play.Release(&Keys::away).what == Do::LetGo && play.halts == 1, "come up, the character is stopped");
		Check(play.Update().what == Do::Nothing && play.halts == 1, "once");
	}
	{
		Play play;
		play.Press(&Keys::toward);
		const Turn other = play.Press(&Keys::away);
		Check(other.what == Do::Take && other.begin && play.hold.Doing() == Key::Away, "the other key takes over");
		const Turn back = play.Release(&Keys::away);
		Check(back.what == Do::Take && !back.pressed && back.begin && play.hold.Doing() == Key::Toward, "and gives it back");
	}
	{
		Play play;
		play.Press(&Keys::away);
		Check(play.Begins(Owner::Other).what == Do::Nothing, "what was pressed after the key is waited for");
		const Turn resumed = play.Begins(Owner::Nobody);
		Check(resumed.what == Do::Take && !resumed.begin, "then the key resumes, not from the start");
		play.Begins(Owner::Other);
		play.Release(&Keys::away);
		Check(play.now.owner == Owner::Other, "one that comes up meanwhile disturbs nothing");
		Check(play.Press(&Keys::away).what == Do::Take && play.hold.Stand(), "pressed again it takes over, and what walked is to be stopped");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::away);
		play.Release(&Keys::away);
		play.Update();
		Check(play.now.owner == Owner::Fight, "a fight cut short goes on when the key comes up");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::away);
		play.Press(&Keys::arrows);
		play.Release(&Keys::away);
		Check(play.Update().what == Do::Nothing && play.now.owner == Owner::Nobody, "not while an arrow is held");
		play.Release(&Keys::arrows);
		play.Update();
		Check(play.now.owner == Owner::Fight, "but also when an arrow came last");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::toward);
		play.Begins(Owner::Other);
		play.Release(&Keys::toward);
		Check(play.now.owner == Owner::Other, "nor while the act key's walk is on");
		play.now.owes = true;
		play.Begins(Owner::Nobody);
		play.Update();
		Check(play.now.owner == Owner::Nobody, "or its outcome to come");
		play.now.owes = false;
		play.Update();
		play.Update();
		Check(play.now.owner == Owner::Fight, "but after it");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::away);
		play.hold.Drop();
		play.now.owner = Owner::Nobody;
		play.Release(&Keys::away);
		play.Update();
		Check(play.now.owner == Owner::Nobody, "the stop key ends the fight for good");
	}
	{
		Play play;
		play.Press(&Keys::away);
		play.hold.Drop();
		play.now.owner = Owner::Nobody;
		Check(play.Update().what == Do::Nothing && play.Update().what == Do::Nothing, "after the stop key a held key does nothing");
		play.Release(&Keys::away);
		Check(play.Press(&Keys::away).what == Do::Take, "until it is pressed again");
	}
}

// The act key pressed while W or S is held: a walk up to the thing, then an order whose outcome is waited for.
void Acting() {
	for (const auto key : {&Keys::toward, &Keys::away}) {
		Play play;
		play.Press(key);
		play.hold.Ordered();
		play.Begins(Owner::Other);
		play.now.owes = true;
		play.now.ms = 1000;
		Check(play.Begins(Owner::Nobody).what == Do::Nothing, "a held key waits for what came of the order");
		play.now.ms = 1900;
		Check(play.Update().what == Do::Nothing, "for a second");
		play.now.owes = false;
		const Turn resumed = play.Update();
		Check(resumed.what == Do::Take && !resumed.pressed && !resumed.begin, "and resumes once it is known");
		Check(!play.hold.Stand(), "with no stop for what the other key set going");
	}
	{
		Play play;
		play.Press(&Keys::away);
		play.Begins(Owner::Other);
		play.now.owes = true;
		play.now.ms = 5000;
		play.Begins(Owner::Nobody);
		play.now.ms = 5999;
		Check(play.Update().what == Do::Nothing, "a portal that does not answer");
		play.now.ms = 6000;
		Check(play.Update().what == Do::Take && play.hold.Stand(), "holds S up for a second and no longer");
	}
	{
		Play play;
		play.Press(&Keys::toward);
		play.now.owes = true;
		for (const uint64_t ms : {1000, 3000, 5900}) {
			play.now.ms = ms;
			Check(play.Begins(Owner::Nobody).what == Do::Nothing, "W has time to wait");
		}
	}
	{
		Play play;
		play.now.owes = true;
		const Turn fresh = play.Press(&Keys::away);
		Check(fresh.what == Do::Take && fresh.pressed && play.hold.Stand(), "pressed afresh S takes over at once, crossing or not");
	}
}

// F, Ctrl+R and Shift+Home beside a held arrow: the last pressed wins, as between W, S and the arrows.
void ArrowHeld() {
	{
		Play play;
		play.Press(&Keys::arrows);
		play.Update();
		Check(play.steps == 2, "a held arrow steps");
		play.Order();
		for (int update = 0; update < 50; ++update) play.Update();
		Check(play.ended == 0 && play.steps == 2 && play.now.owner == Owner::Other, "an order given while it is held is not ended by it");
		play.now.owner = Owner::Nobody;
		play.now.owes = true;
		play.now.ms = 1000;
		play.Update();
		play.now.ms = 1900;
		play.Update();
		Check(play.steps == 2 && play.now.owes, "nor is what came of it talked over");
		play.now.owes = false;
		play.Update();
		Check(play.steps == 3, "told, the arrow still held walks on");
	}
	{
		Play play;
		play.Press(&Keys::arrows);
		play.Order();
		play.now.owner = Owner::Nobody;
		play.now.owes = true;
		play.now.ms = 5000;
		play.Update();
		play.now.ms = 5999;
		play.Update();
		Check(play.steps == 1, "a portal that does not answer");
		play.now.ms = 6000;
		play.Update();
		Check(play.steps == 2, "holds it up as long as it does S");
	}
	{
		Play play;
		play.Order();
		play.Update();
		play.Press(&Keys::arrows);
		Check(play.ended == 1 && play.steps == 1, "an arrow pressed after the order ends it at once");
		play.now.owes = true;
		play.Release(&Keys::arrows);
		play.now.owes = true;
		play.Press(&Keys::arrows);
		Check(play.steps == 2 && !play.now.owes, "and one pressed before its outcome is known does not wait for that");
	}
	{
		Play play;
		play.Press(&Keys::arrows);
		play.Order();
		play.Update();
		play.Release(&Keys::arrows);
		play.Update();
		Check(play.ended == 0 && play.now.owner == Owner::Other, "one that comes up meanwhile disturbs nothing");
	}
	{
		Play play;
		play.Press(&Keys::arrows);
		play.Order();
		play.before.arrows = false; // a second arrow added to the first
		play.Update();
		Check(play.ended == 1, "another arrow added counts as pressed");
	}
	{
		// In the middle of a cast, when no order to walk may be given.
		Play play;
		play.Order();
		play.now.casting = true;
		play.Press(&Keys::arrows);
		play.Update();
		Check(play.ended == 0 && play.steps == 0, "an arrow pressed during a cast waits for it");
		play.now.casting = false;
		play.Update();
		Check(play.ended == 1 && play.steps == 1, "and then ends what it was pressed after");
		play.now.casting = true;
		play.Press(&Keys::arrows);
		play.before.arrows = false;
		play.Update();
		play.Order();
		play.now.casting = false;
		play.Update();
		Check(play.ended == 1, "but not an order pressed after it");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::arrows);
		play.Update();
		Check(play.ended == 0 && play.steps == 0 && play.now.owner == Owner::Fight, "a fight whose key is held is not ended");
		play.now.owner = Owner::Nobody;
		play.now.owes = true;
		play.Update();
		Check(play.steps == 1, "the arrow pressed since goes on as soon as it is over");
	}
	{
		Play play;
		play.Press(&Keys::arrows);
		play.Press(&Keys::toward);
		play.hold.Ordered();
		play.Release(&Keys::toward);
		play.Update();
		Check(play.halts == 1 && play.steps >= 2, "W that comes up gives back to the arrow at once");
		play.Order();
		play.hold.Drop();
		play.now.owner = Owner::Nobody;
		const int steps = play.steps;
		play.Update();
		Check(play.steps == steps, "and the stop key ends the arrow too");
	}
}

// A menu, a dialogue or another window in front.
void Leaving() {
	Play play{.fightHeld = true};
	play.Begins(Owner::Fight);
	play.Press(&Keys::away);
	play.hold.Ordered();
	Check(play.hold.Leave(true) && !play.hold.Leave(true), "the character on its way is stopped, once");
	play.now.owner = Owner::Nobody;
	Check(play.Update().what == Do::Nothing && play.Update().what == Do::Nothing && play.now.owner == Owner::Nobody,
		"back in play neither the key held on nor the fight goes on");
	play.Release(&Keys::away);
	play.Press(&Keys::away);
	Check(!play.hold.Leave(true), "one that stands is not stopped");
	play.Press(&Keys::away);
	play.hold.Ordered();
	Check(!play.hold.Leave(false), "nor one that something else sent on its way");
}

void Struck() {
	Play play;
	play.now.body = Body::Busy;
	Check(play.Press(&Keys::away).what == Do::Take && play.hold.Busy(), "a key pressed in the middle of a blow is taken at once");
	Check(play.Update().what == Do::Nothing, "it waits for the end of it");
	play.now.body = Body::Standing;
	Check(play.Update().what == Do::Look && play.hold.Standing(), "and looks in the very update that frees the character");
	Check(play.Update().what == Do::Nothing, "once");
	play.now.body = Body::Unknown;
	Check(play.Update().what == Do::Nothing && !play.hold.Standing() && !play.hold.Busy(), "what cannot be read is neither");
}

void Dying() {
	{
		using namespace GroundItemLayout;
		Check(BodyOf(Death) == Body::Down && BodyOf(Dead) == Body::Down, "dying and dead are down");
		for (const uint32_t mode : {Attack1, Cast, Kick, Sequence, HitRecovery, Block, KnockedBack}) Check(BodyOf(mode) == Body::Busy, "a blow given or taken is busy");
		Check(BodyOf(GroundItemLayout::Run) == Body::Walking && BodyOf(TownWalk) == Body::Walking && BodyOf(Neutral) == Body::Standing && BodyOf(99) == Body::Unknown,
			"walking, standing and what is no mode");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::toward);
		play.Press(&Keys::away);
		play.hold.Ordered();
		play.now.body = Body::Down;
		Check(play.Update().what == Do::LetGo && play.halts == 0, "death ends the hold, and nobody is stopped");
		play.now.body = Body::Standing;
		Check(play.Update().what == Do::Nothing && play.Update().what == Do::Nothing && play.now.owner == Owner::Nobody,
			"neither key nor the fight they cut short comes back after it");
	}
	{
		Play play{.now = {.body = Body::Down, .session = 1, .level = 2}};
		Check(play.Press(&Keys::away).what == Do::Nothing, "a key pressed when dead does nothing");
	}
}

// A cast that is not over: an order to walk given now would be lost.
void Casting() {
	{
		Play play;
		play.Press(&Keys::away);
		play.now.casting = true;
		Check(play.Begins(Owner::Nobody).what == Do::Nothing, "a held key waits for the end of a cast");
		play.now.casting = false;
		const Turn resumed = play.Update();
		Check(resumed.what == Do::Take && !resumed.pressed && !resumed.begin, "and backs away again after it");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.now.casting = true;
		Check(play.Press(&Keys::away).what == Do::CutFight, "pressed during a held fight's cast it ends the fight, which would cast on");
		play.now.owner = Owner::Nobody;
		Check(play.Update().what == Do::Nothing, "waits for that cast");
		play.now.casting = false;
		const Turn late = play.Update();
		Check(late.what == Do::Take && late.pressed && late.begin, "and then answers as a key just pressed");
		play.Release(&Keys::away);
		play.Update();
		Check(play.now.owner == Owner::Fight, "the fight goes on when it comes up");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.now.casting = true;
		play.now.body = Body::Busy;
		const Turn turn = play.Press(&Keys::away);
		Check(turn.what == Do::Take && turn.pressed && play.hold.Busy(), "with the cast seen under way it answers at once");
		play.now.casting = false;
		play.now.body = Body::Standing;
		Check(play.Update().what == Do::Look, "and goes when that is over");
	}
	{
		Play play;
		play.now.casting = true;
		play.Press(&Keys::away);
		play.Release(&Keys::away);
		play.now.casting = false;
		Check(play.Update().what == Do::Nothing, "one that came up before its turn has none");
	}
	{
		Play play;
		play.Press(&Keys::away);
		play.now.casting = true;
		Check(play.Update().what == Do::Nothing && play.now.owner == Owner::Hold, "one that walks already walks on");
	}
}

// Another level: what was under way ended with the one before.
void Borders() {
	const auto cross = [](Play& play, int level) { play.now.level = level; play.now.owner = Owner::Nobody; return play.Update(); };
	{
		Play play;
		play.Press(&Keys::toward);
		Check(cross(play, 0).what == Do::Nothing && cross(play, 3).what == Do::Nothing && play.Update().what == Do::Nothing, "W held across a border does nothing more");
		play.Release(&Keys::toward);
		Check(play.Press(&Keys::toward).what == Do::Take, "until it is pressed again");
	}
	{
		Play play;
		play.Press(&Keys::toward);
		play.now.level = 3;
		play.now.owner = Owner::Nobody;
		play.before.toward = false; // let go and pressed again between two updates
		Check(play.Update().what == Do::Take, "one pressed as the level changes counts");
	}
	{
		Play play;
		play.Press(&Keys::away);
		const Turn on = cross(play, 3);
		Check(on.what == Do::Take && on.begin && play.hold.Doing() == Key::Away, "S goes on, from the start");
	}
	{
		Play play;
		play.Press(&Keys::toward);
		play.Press(&Keys::away);
		cross(play, 3);
		Check(play.Release(&Keys::away).what == Do::LetGo && play.Update().what == Do::Nothing, "a W held under S does not come back");
	}
	{
		Play play{.fightHeld = true};
		play.Begins(Owner::Fight);
		play.Press(&Keys::toward);
		cross(play, 3);
		play.Update();
		Check(play.now.owner == Owner::Nobody, "nor does the fight that W had cut short");
	}
}

void Toward() {
	Hold hold;
	Check(hold.Untold(), "with nothing chosen that is told");
	Check(hold.Follow(Thing(1)) && hold.Names() && !hold.Names(), "a target is named once");
	Check(!hold.Follow(Thing(1, EntityRadar::Kind::Enemy, {90, 90})), "wherever it goes");
	Check(!hold.Untold(), "one used up on the way was spoken for");
	Check(hold.Near(Thing(1), 2, 3) == Step::Arrived && hold.Near(Thing(1), 2, 3) == Step::Stay, "its arrival is told once");
	hold.End();
	Check(hold.Over() && hold.Follow(Thing(2)) && !hold.Over() && hold.Names(), "another one is walked to from then on");
	Check(hold.Near(Thing(2), 2, 3) == Step::Arrived, "and arrived at");
	// A teleport pad first, taken with the act key, W held all the while.
	Hold across;
	const auto pad = Thing(7, EntityRadar::Kind::Object, {60, 60});
	across.Follow(Thing(3));
	Check(across.Near(pad, 2, 3) == Step::Arrived && across.Near(pad, 2, 3) == Step::Stay, "the pad is arrived at");
	Check(!across.Follow(Thing(3)) && across.Near(Thing(3), 30, 3) == Step::Walk && across.Near(Thing(3), 2, 3) == Step::Arrived,
		"and past it the target");
	Check(across.Near(Thing(3), 2, 3) == Step::Stay, "each once");
}

void Away() {
	using From = Hold::From;
	using Refusal = Hold::Refusal;
	const auto chest = Thing(9, EntityRadar::Kind::Object), beast = Thing(1);
	{
		Hold hold;
		Check(hold.Answers() && !hold.Answers(), "the first thing said answers the key");
		Check(hold.Flee(true, &chest) == From::Enemies, "enemies are what it gets away from");
		Check(hold.Flee(false, &beast) == From::Target, "then the enemy left behind");
		Check(hold.Flee(false, &chest) == From::NoEnemies && hold.Flee(false, nullptr) == From::NoEnemies, "but nothing else after enemies");
		hold.End();
		Check(hold.Flee(false, nullptr) == From::Nothing, "told once");
		Check(hold.Flee(true, nullptr) == From::Again && hold.Flee(true, nullptr) == From::Enemies, "they come back and it goes on");
	}
	{
		Hold hold;
		Check(hold.Flee(false, &chest) == From::Target, "with no enemy from the start it is the target, whatever that is");
	}
	{
		Hold hold;
		Check(hold.Refused({50, 50}, true, 1000) == Refusal::Round && hold.Refused({50, 50}, true, 2000) == Refusal::Round, "a way refused is gone round");
		Check(hold.Refused({50, 50}, true, 3000) == Refusal::Cornered && hold.Waits(4999) && !hold.Waits(5000), "three times, then it is cornered for a while");
		Check(hold.Refused({50, 50}, false, 6000) == Refusal::Stand, "which is told once");
		hold.At({53, 50});
		Check(hold.Refused({53, 50}, false, 9000) == Refusal::Stand, "while it stays about there");
		hold.At({60, 50});
		Check(hold.Refused({60, 50}, false, 12000) == Refusal::Cornered, "and again elsewhere");
	}
}

void Unread() {
	Hold hold;
	Check(!hold.Unread(1000) && !hold.Unread(2900) && hold.Unread(3000), "the world unread for two seconds is told");
	hold.End();
	Check(!hold.Unread(3200), "once");
	Hold stands;
	Check(!stands.Unread(1000) && stands.Near(Thing(1), 2, 3) == Step::Arrived, "W stands at its target after a look that failed");
	Check(!stands.Unread(9000), "so a later one is the first again");
	Hold other;
	Check(other.Flee(true, nullptr) == Hold::From::Enemies && !other.Unread(1000) && !other.Over(), "one look that fails ends nothing");
	other.Seen();
	Check(!other.Unread(9000) && !other.Unread(10900) && other.Unread(11000), "and the time is counted from the last good one");
}
}

int main() {
	WhoHasIt();
	Acting();
	ArrowHeld();
	Casting();
	Leaving();
	Struck();
	Dying();
	Borders();
	Toward();
	Away();
	Unread();
	Passed();
}
