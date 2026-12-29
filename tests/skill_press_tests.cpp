#include "skill_press.h"
#include "skill_facts.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <deque>
#include <random>
#include <string>
#include <vector>

// The skill keys against a game played here: a server that answers in order after `delay` ms, or not at all.
using namespace D2RAccess;
using namespace SkillPress;
using Play::Command;
using SkillCastPlan::NoSkill;

namespace {
constexpr int Attack = 0, FireBolt = 36, FrozenArmor = 40, CorpseExplosion = 74, Teleport = 54, Prayer = 99, Zeal = 106, Vigor = 115;
constexpr uint64_t Step = 16, BlowMs = 300, ServerMs = 40;

struct Played final : Game {
	struct Sent { uint64_t arrives = 0; int skill = NoSkill; Hand hand = Hand::Left; bool held = false; };
	struct Shown { uint64_t at = 0; int skill = NoSkill; Hand hand = Hand::Left; bool blow = false; };

	Presses presses;
	Play::Requests requests;
	uint64_t ms = 1000, delay = 100;
	// The client's own hand changes at once and no answer changes it again. The other way, it changes with the answer.
	// Which of the two D2R does is still to be seen (docs/live-checks.md).
	bool local = false;
	std::array<int, 16> slots{};
	std::array<Hand, 16> goes{};
	Hands server{Attack, Prayer}, client = server;
	Position heading{};
	std::deque<Sent> toServer;
	std::deque<Shown> toClient;
	std::vector<Cast> casts;
	std::vector<std::string> said;
	uint64_t gaveBack = 0; // when the hand was last asked for anything
	std::vector<bool> refuses;          // one for each Select to come: the server drops it
	size_t selects = 0;
	bool bySkill = true;                // the game can be asked for a skill in no slot
	// No Select is taken while the character acts. Whoever changes the hand first judges that: a client that changed
	// it for a server that then does not is one no mod could tell from the truth.
	bool deaf = false;
	uint64_t jitter = 0, last = 0;      // of the way to the server, whose order stays
	std::mt19937* random = nullptr;
	int wrong = 0;                      // casts that reached the server while the hand held another skill
	uint64_t actingTill = 0, strikes = 0, sentAt = 0;
	Mover mover = Mover::Nobody;
	bool dead = false, struck = false, owed = false;
	Cast fight;
	unsigned refusals = 0;
	int mana = 1000;                    // casts it is enough for
	bool walking = false;
	uint64_t far = 0, thereAt = 0;      // how long the walk up to the enemy takes, and when it is over
	bool same = true;                   // the enemy chosen is still the one walked up to
	// With a length the client shows a cast for one update, or none, though the server takes no other for as long.
	uint64_t castMs = 0, busyTill = 0, taken = 0, hurtTill = 0;
	bool shows = true;
	int lost = 0;

	Played() {
		slots.fill(NoSkill);
		slots[0] = FireBolt;
		slots[1] = FrozenArmor;
		slots[2] = Prayer;
		slots[3] = Vigor;
		slots[4] = Teleport;
		slots[5] = CorpseExplosion;
		slots[6] = Zeal;
		goes.fill(Hand::Right);
		goes[6] = Hand::Left;
	}

	uint64_t Arrives() {
		const uint64_t on = ms + delay / 2 + (jitter ? (*random)() % jitter : 0);
		return last = std::max(last, on);
	}
	int SkillIn(int slot) override { return slots[static_cast<size_t>(slot)]; }
	bool CanSelect() override { return true; }
	bool Select(int slot) override { return Hold(goes[static_cast<size_t>(slot)], slots[static_cast<size_t>(slot)]); }
	std::optional<Hand> SlotHand(int slot) override { return goes[static_cast<size_t>(slot)]; }
	bool CanHold() override { return bySkill; }
	bool Hold(Hand hand, int skill) override {
		const bool dropped = selects < refuses.size() && refuses[selects];
		++selects;
		gaveBack = ms;
		if (dropped || (local && deaf && Acting())) return true;
		toServer.push_back({Arrives(), skill, hand, true});
		if (local) client.Of(hand) = skill;
		return true;
	}
	void Order(const Cast& cast) {
		sentAt = ms;
		if (castMs && mana <= 0) return; // the client itself refuses it; elsewhere the count can't be read
		casts.push_back(cast);
		taken += castMs != 0;
		if (castMs && shows) actingTill = ms + Step + 1;
		toServer.push_back({Arrives(), cast.skill, cast.hand});
	}
	Went Give(const Cast& cast) override {
		if (SkillFacts::Fights(cast.skill)) {
			fight = cast;
			mover = Mover::Fight;
			thereAt = ms + far;
			struck = owed = false;
			return Went::Fights;
		}
		Order(cast);
		return SkillFacts::MovesPlayer(cast.skill) || cast.skill == CorpseExplosion ? Went::Again : Went::Once;
	}
	Mover Has() override { return mover; }
	bool WalksUp() override { return mover == Mover::Fight && ms < thereAt; }
	bool SameEnemy() override { return same; }
	void EndFight(const char*, bool) override { mover = Mover::Nobody; }
	void Release() override { if (struck) mover = Mover::Nobody; else owed = true; }
	uint64_t Strikes() override { return strikes; }
	uint64_t CastMs() override { return castMs; }
	uint64_t SentAt() override { return sentAt; }
	void Counted() override {}
	unsigned Refusals() override { return refusals; }
	bool GaveBack() override { return false; }
	void Say(Word word, int skill) override {
		static constexpr const char* Words[] = {"Refused ", "Empty ", "Not taken ", "", "Instead ", "Dead "};
		said.push_back(Words[static_cast<size_t>(word)] + std::to_string(skill));
	}
	void SayLost(Hand, int skill, int) override { said.push_back("Off " + std::to_string(skill)); }
	void Note(const std::string&) override {}

	bool Acting() const { return ms < actingTill; }
	void Serve() {
		while (!toServer.empty() && toServer.front().arrives <= ms) {
			const Sent sent = toServer.front();
			toServer.pop_front();
			const uint64_t back = sent.arrives + (delay - delay / 2);
			if (sent.held && deaf && !local && Acting()) continue;
			if (sent.held) {
				server.Of(sent.hand) = sent.skill;
				toClient.push_back({back, sent.skill, sent.hand});
			} else {
				wrong += !SkillFacts::Same(server.Of(sent.hand), sent.skill);
				if (castMs) {
					// It acts in its own steps, and drops what comes before the last cast is over.
					const uint64_t begins = (sent.arrives + ServerMs - 1) / ServerMs * ServerMs;
					if (begins < busyTill) { ++lost; continue; }
					busyTill = begins + castMs;
					--mana;
				} else if (mana > 0) { --mana; toClient.push_back({.at = back, .blow = true}); }
			}
		}
		while (!toClient.empty() && toClient.front().at <= ms) {
			const Shown shown = toClient.front();
			toClient.pop_front();
			if (shown.blow) actingTill = ms + BlowMs;
			else if (!local) client.Of(shown.hand) = shown.skill;
		}
	}
	void Update() {
		ms += Step;
		Serve();
		presses.Tick(*this, {.ms = ms, .hands = client, .acting = Acting(), .busy = Acting() || ms < hurtTill, .dead = dead, .still = !Acting() && !walking, .heading = heading, .taken = taken}, requests);
		if (mover == Mover::Fight && ms >= thereAt && !Acting() && !presses.Busy(strikes)) { // as CombatService::Fight is told
			Order(fight);
			++strikes;
			Check(presses.Busy(strikes), "a blow just given holds the keys that walk, before the next update hears of it");
			struck = true;
			if (owed) mover = Mover::Nobody;
		}
	}
	void Run(uint64_t length) { for (const uint64_t end = ms + length; ms < end;) Update(); }
	void Press(Command command) { if (requests.Down(command, 0)) requests.Begin(command, false, heading); }
	void Tap(Command command, uint64_t length = 50) {
		Press(command);
		Run(length);
		requests.Up(command);
	}
	bool Settled(uint64_t within = 8000) {
		Run(within);
		return presses.Idle() && !presses.Busy(strikes) && wrong == 0;
	}
	size_t Casts(int skill) const { return static_cast<size_t>(std::ranges::count(casts, skill, &Cast::skill)); }
};

void OnePress() {
	for (const uint64_t delay : {40, 100, 400}) for (const bool local : {false, true}) {
		Played game;
		game.delay = delay;
		game.local = local;
		game.Tap(Command::Skill1);
		Check(game.Settled() && game.Casts(FireBolt) == 1, "a tap casts once");
		Check(game.server.right == Prayer && game.said.empty(), "and the aura is back without a word");
		game.Tap(Command::Skill2);
		Check(game.Settled() && game.Casts(FrozenArmor) == 1 && game.server.right == Prayer, "so does a skill that is no fight");
		game.Press(Command::Skill1);
		game.Run(3000);
		Check(game.Casts(FireBolt) > 3, "a held key goes on");
		game.requests.Up(Command::Skill1);
		Check(game.Settled() && game.server.right == Prayer, "and stops when it comes up");
		game.Tap(Command::Skill4);
		Check(game.Settled() && game.server.right == Vigor && game.said == std::vector<std::string>{std::to_string(Vigor)}, "an aura's key switches to it for good");
	}
	Played game;
	game.Tap(Command::Skill8);
	Check(game.Settled() && game.casts.empty() && game.said.size() == 1, "a slot without a skill says so");
	game.refuses.assign(8, true);
	game.Tap(Command::Skill1);
	Check(game.Settled() && game.casts.empty() && game.said.back() == "Refused 36", "a skill the server never gives is refused, and not cast");
}

void Directions() {
	const auto way = [](const Cast& cast) { return cast.away ? 'S' : cast.arrow.y < 0 ? 'U' : cast.arrow.x > 0 ? 'R' : '-'; };
	for (const uint64_t delay : {100, 400}) for (const uint64_t after : {0, 32, 200}) for (const bool arrow : {false, true}) {
		// S or the arrow is let go `after` the press, before the cast can go out or not.
		Played game;
		game.delay = delay;
		if (arrow) game.heading = {0, -1}; else game.Press(Command::Away);
		game.Press(Command::Skill5);
		if (after) game.Run(after);
		game.heading = {};
		game.requests.Up(Command::Away);
		game.Run(50);
		game.requests.Up(Command::Skill5);
		Check(game.Settled() && game.Casts(Teleport) == 1 && way(game.casts[0]) == (arrow ? 'U' : 'S'), "an escape goes the way that was held at the press");
	}
	for (const uint64_t delay : {100, 400}) {
		Played game;
		game.delay = delay;
		game.Press(Command::Away);
		game.Press(Command::Skill5);
		game.Run(2000);
		const size_t casts = game.casts.size();
		Check(casts > 1 && std::ranges::all_of(game.casts, &Cast::away), "held on it is cast again, away");
		game.requests.Up(Command::Away);
		game.Run(3000);
		Check(game.casts.size() == casts && game.presses.Idle(), "and with S up it ends there: no hop onto the target");
		Check(game.Settled(), "with nothing left over");
	}
	{
		Played game;
		game.delay = 400;
		game.heading = {0, -1};
		game.Press(Command::Skill5);
		game.Run(100);
		game.heading = {1, 0};
		game.Run(100);
		game.requests.Up(Command::Skill5);
		game.heading = {};
		Check(game.Settled() && way(game.casts[0]) == 'R', "a direction turned before the cast is followed");
	}
	{
		Played game;
		game.Press(Command::Skill5);
		game.Run(1000);
		Check(game.casts.size() > 1 && way(game.casts.back()) == '-', "with none held it goes to the target");
		game.Press(Command::Away);
		game.Run(700);
		Check(game.casts.back().away, "S pressed later turns it away");
	}
}

void TwoTaps() {
	for (const uint64_t delay : {40, 100, 400}) for (const uint64_t apart : {0, 50, 200}) for (const Command second : {Command::Skill1, Command::Skill2, Command::Skill4}) {
		Played game;
		game.delay = delay;
		if (apart) game.Tap(Command::Skill1, apart);
		else { game.Press(Command::Skill1); game.requests.Up(Command::Skill1); }
		game.Tap(second);
		Check(game.Settled() && game.said.size() == (second == Command::Skill4), "two quick taps");
		const size_t casts = second == Command::Skill4 ? 1 : 2;
		Check(game.casts.size() == casts && game.casts[0].skill == FireBolt, "each casts once, the first first");
		if (casts == 2) Check(game.casts[1].skill == game.SkillIn(Play::SkillSlot(second)), "and then the second");
	}
	{
		Played game;
		game.delay = 100;
		game.refuses = {true};
		game.Tap(Command::Skill1);
		game.Tap(Command::Skill2);
		Check(game.Settled() && game.said == std::vector<std::string>{"Refused 36"} && game.casts.size() == 1 && game.casts[0].skill == FrozenArmor,
			"a first the server refused is said, and the second goes out");
	}
	{
		// Busy, being hit say, for longer than a tap waits.
		Played game;
		game.actingTill = game.ms + 1000;
		game.Tap(Command::Skill2);
		const uint64_t pressed = game.ms;
		game.Tap(Command::Skill5);
		game.Run(QueueMs - 50);
		Check(game.said == std::vector<std::string>{"Refused 40"}, "one that cannot go out makes room, and that is said");
		while (game.casts.empty() && game.ms - pressed < 5000) game.Update();
		Check(game.Casts(Teleport) == 1 && game.ms - pressed < FreeMs, "for the later one, in time");
	}
	{
		// The act key's blow, struck while a skill key waits for the character, is not that key's cast.
		Played game;
		game.actingTill = game.ms + 300;
		game.Tap(Command::Skill2);
		++game.strikes;
		game.Run(50);
		game.Tap(Command::Skill5);
		Check(game.Settled() && game.casts.size() == 2 && game.casts[0].skill == FrozenArmor, "it still has its turn before the next");
	}
	{
		Played game;
		game.actingTill = game.ms + 60000;
		game.Tap(Command::Skill2);
		game.Tap(Command::Skill5);
		game.Run(FreeMs);
		Check(game.casts.empty() && game.said.size() == 2 && game.presses.Idle(), "neither goes off long after it was pressed");
	}
	for (const bool same : {false, true}) {
		// An escape does not wait behind an attack; mashed, it does not begin anew.
		Played game;
		game.delay = 400;
		game.Tap(same ? Command::Skill5 : Command::Skill1);
		game.Press(Command::Away);
		game.Tap(Command::Skill5);
		game.Tap(Command::Skill5);
		Check(game.Settled() && game.Casts(FireBolt) == 0, "an escape takes the place of an attack");
		Check(!game.casts.empty() && game.casts.size() <= 2 && std::ranges::all_of(game.casts, &Cast::away), "and of a hop toward the target");
	}
	{
		// A held key goes on once the tap after it has cast.
		Played game;
		game.Press(Command::Skill1);
		game.Run(30);
		game.Tap(Command::Skill2);
		game.Run(3000);
		Check(game.casts[0].skill == FireBolt && game.casts[1].skill == FrozenArmor && game.Casts(FrozenArmor) == 1 && game.casts.back().skill == FireBolt, "a tap goes between");
		game.requests.Up(Command::Skill1);
		Check(game.Settled() && game.server.right == Prayer, "and all is given back");
	}
}

// 2026-12-27, three times: the first of two keys still had to walk to its enemy, and the second threw it away.
void WalkingUp() {
	using Words = std::vector<std::string>;
	for (const uint64_t far : {400, 1500, 4000}) {
		Played game;
		game.far = far;
		game.castMs = 520;
		game.Tap(Command::Skill1, 200);
		game.Tap(Command::Skill2);
		Check(game.Settled() && game.casts.size() == 2 && game.casts[0].skill == FireBolt && game.casts[1].skill == FrozenArmor && game.said.empty(),
			"two keys in a row are both cast, however far the first has to walk");
	}
	for (const uint64_t apart : {100, 700, 1100}) {
		Played game;
		game.far = 1500;
		game.castMs = 520;
		game.Tap(Command::Skill1);
		game.Run(apart);
		const uint64_t there = game.thereAt;
		game.Tap(Command::Skill1);
		Check(game.thereAt == there, "the same key again does not begin the walk anew");
		game.Run(1500 - apart);
		Check(game.casts.size() == 1, "its first press casts on arriving");
		Check(game.Settled() && game.casts.size() == 2 && game.said.empty(), "and the second after it");
	}
	{
		Played game;
		game.far = 1500;
		game.Tap(Command::Skill1);
		game.Run(700);
		game.same = false;
		game.Tap(Command::Skill1);
		game.same = true;
		Check(game.Settled() && game.casts.size() == 1 && game.said.empty(), "at another enemy it goes there at once");
	}
	{
		Played game;
		game.far = 3000;
		game.Tap(Command::Skill1);
		game.Run(700);
		const uint64_t pressed = game.ms;
		game.Tap(Command::Skill2);
		while (game.casts.empty() && game.ms - pressed < 5000) game.Update();
		Check(game.casts[0].skill == FrozenArmor && game.ms - pressed < 300, "another key a while later is a change of mind: it goes at once");
		Check(game.Settled() && game.casts.size() == 1 && game.said == Words{"Instead 40"}, "and is named, since the first is not cast");
	}
	{
		Played game;
		game.far = 1500;
		game.Press(Command::Skill1);
		game.Run(700);
		game.Tap(Command::Skill2);
		game.Run(4000);
		Check(game.casts[0].skill == FrozenArmor && game.casts.back().skill == FireBolt && game.said.empty(), "one still held has its turn after it, and nothing is said");
		game.requests.Up(Command::Skill1);
		Check(game.Settled(), "until it comes up");
	}
	{
		Played game;
		game.far = 1500;
		game.Tap(Command::Skill1);
		game.Run(100);
		game.Tap(Command::Skill2);
		game.Run(100);
		game.Tap(Command::Skill5);
		Check(game.Settled() && game.casts.size() == 2 && game.casts[0].skill == FireBolt && game.casts[1].skill == Teleport && game.said == Words{"Instead 54"},
			"one waits at a time: a third key takes the place of the second, and is named");
	}
	{
		Played game;
		game.far = 3000;
		game.Tap(Command::Skill1);
		game.Tap(Command::Skill2);
		game.Run(700);
		game.Tap(Command::Skill2);
		Check(game.Settled() && game.casts.size() == 1 && game.casts[0].skill == FrozenArmor && game.said == Words{"Instead 40"}, "the one that waits, pressed again, waits no more");
	}
	{
		Played game;
		game.far = 60000;
		game.Press(Command::Skill1);
		game.Run(100);
		game.Tap(Command::Skill2);
		game.Run(WalkMs + 500);
		Check(game.casts.size() == 1 && game.casts[0].skill == FrozenArmor, "nobody waits for ever behind a walk that does not arrive");
	}
}

// MEASURED 2026-12-27: the game showed a cast of half a second for 15 to 150 ms, or not at all.
void HardlyShown() {
	for (const bool shows : {true, false}) for (const uint64_t apart : {16, 100, 231, 380}) for (const Command second : {Command::Skill1, Command::Skill2}) {
		Played game;
		game.delay = 40;
		game.castMs = 520;
		game.shows = shows;
		game.Tap(Command::Skill1, apart);
		game.Tap(second);
		Check(game.Settled() && game.casts.size() == 2 && game.lost == 0, "the second of two taps waits until the first cast is over");
		Check(game.said.empty() && game.server.right == Prayer, "and nothing is refused");
	}
	for (const Command key : {Command::Skill1, Command::Skill6}) {
		Played game;
		game.castMs = 520;
		game.shows = false;
		game.Press(key);
		game.Run(5000);
		Check(game.said.empty() && !game.presses.Idle() && game.casts.size() > 5, "a held key goes on casting, though nothing of it shows");
		game.mana = 0;
		game.Run(2500);
		Check(game.said.size() == 1 && game.presses.Idle(), "and is refused once the game takes no more");
	}
}

// 2026-12-27: a held key gave an order every 400 ms for a cast of 520, and the server dropped two in five.
void HeldCasts() {
	for (const uint64_t length : {160, 280, 520, 800}) for (const bool shows : {true, false}) for (const Command key : {Command::Skill1, Command::Skill6}) {
		Played game;
		game.delay = 40;
		game.castMs = length;
		game.shows = shows;
		game.Press(key);
		game.Run(10000);
		Check(game.lost == 0, "each order of a held key is a cast");
		Check(game.casts.size() > 10000 / (std::max(length, key == Command::Skill1 ? 0 : RepeatMs) + CastGate::GrainMs + 3 * Step), "and they come as fast as the character casts");
		game.requests.Up(key);
		Check(game.Settled() && game.lost == 0, "to the last");
	}
}

// The hand is given back by the same clock the next cast goes by.
void HandAfterTheCast() {
	constexpr uint64_t Late = 3 * Step;
	const auto back = [](Played& game) { return game.gaveBack - game.sentAt; };
	for (const uint64_t length : {280, 520, 800}) for (const bool shows : {true, false}) for (const Command key : {Command::Skill1, Command::Skill2}) {
		Played game;
		game.castMs = length;
		game.shows = shows;
		game.Tap(key);
		Check(game.Settled() && game.casts.size() == 1 && game.server.right == Prayer, "the hand is given back after a cast");
		Check(back(game) >= length && back(game) <= length + CastGate::GrainMs + Late, "once the cast is over, however little of it shows");
	}
	{
		// The server never took it, and how long it would have lasted isn't known either.
		Played game;
		game.mana = 0;
		game.Tap(Command::Skill2);
		Check(game.Settled() && game.server.right == Prayer, "a cast nobody ever saw does not keep the hand");
		Check(back(game) >= CastGate::UnseenMs && back(game) <= CastGate::UnseenMs + Late, "nor for longer than one of no known length counts");
	}
	{
		// A hit ends the animation early: the character acts no more, and is busy being hit.
		Played game;
		game.castMs = 520;
		game.Tap(Command::Skill2);
		while (game.casts.empty()) game.Update();
		game.hurtTill = game.ms + 200;
		Check(game.Settled() && game.server.right == Prayer && back(game) >= 520 && back(game) <= 520 + CastGate::GrainMs + Late,
			"a cast cut short by a hit gives the hand back when it would have been over");
	}
}

// A hop that moves nobody ends the hold, and says so of the press it belongs to alone.
void HopsOfNoUse() {
	Played game;
	game.Press(Command::Skill5);
	game.Run(1000);
	++game.refusals;
	game.Run(100);
	const size_t casts = game.casts.size();
	Check(casts > 1 && game.presses.Idle(), "told that it did not move, the player's held key hops no more");
	game.Run(2000);
	Check(game.casts.size() == casts && game.said.empty(), "and nothing is said on top");
	game.requests.Up(Command::Skill5);
	game.Press(Command::Skill1);
	game.Run(Step);
	Check(game.casts.size() == casts, "fixture: the next key waits for its hand");
	++game.refusals;
	game.Run(2000);
	Check(game.casts.size() > casts + 2, "a key pressed before that was told goes on");
}

// 2026-12-27: Attack on both hands, and its only key assigned for the left: the right one kept the last spell, in silence.
void HandOfTheSlot() {
	for (const uint64_t delay : {40, 100, 400}) for (const bool local : {false, true}) for (const bool bySkill : {false, true}) {
		Played game;
		game.delay = delay;
		game.local = local;
		game.bySkill = bySkill;
		game.slots[7] = Attack;
		game.goes[7] = Hand::Left;
		game.server = game.client = {Attack, Attack};
		game.Tap(Command::Skill1);
		Check(game.Settled() && game.Casts(FireBolt) == 1 && game.server == game.client, "a spell between blows");
		if (bySkill) Check(game.server == Hands{Attack, Attack} && game.said.empty(), "the right hand has its attack back");
		else Check(game.server == Hands{Attack, FireBolt} && game.said == std::vector<std::string>{"Off 0"}, "or that it has not is said, once");
	}
}

// What the stop key asks before it lets go of the target (keyboard_service.cpp).
void SomethingToStop() {
	for (const uint64_t delay : {100, 400}) {
		Played game;
		game.delay = delay;
		Check(game.presses.Idle(), "with nothing pressed there is nothing to stop");
		game.Press(Command::Skill5);
		for (int update = 0; update < 200; ++update) {
			game.Update();
			Check(!game.presses.Idle(), "a held key is something to stop from its press on, between its casts too");
		}
		game.presses.Drop();
		Check(game.presses.Idle(), "stopped, there is nothing left");
		game.Run(1000);
		Check(game.presses.Idle(), "though the key is still held");
	}
	Played game;
	game.actingTill = game.ms + 60000;
	game.Tap(Command::Skill2);
	Check(!game.presses.Idle() && game.presses.Pending() == 1 && game.presses.Taken() == 1, "a tap still waiting to be cast is something to stop");
	game.Tap(Command::Skill5);
	Check(!game.presses.Idle() && game.presses.Pending() == 4 && game.presses.Taken() == 2, "and so is one waiting behind it");
	const size_t casts = game.casts.size();
	game.presses.Drop();
	game.actingTill = 0;
	Check(game.presses.Idle() && game.presses.Pending() < 0 && game.Settled() && game.casts.size() == casts, "stopped, neither is cast");
	game.Press(Command::Skill1);
	game.Run(1000);
	Check(!game.casts.empty() && game.presses.Pending() < 0, "a key that has cast and is held on keeps no order waiting");
}

// An order pressed after a tap asks this to know whether it may begin (waiting_order.h).
void WalkingUpIsStillToCast() {
	Played game;
	game.far = 1000;
	game.Tap(Command::Skill7);
	game.Run(300);
	Check(game.presses.Pending() == 6 && game.presses.WalkingUp(), "a tap that walks up to its enemy has yet to strike");
	Check(game.ms - game.presses.PressedAt() >= 300, "and since when is known");
	game.Run(3000);
	Check(game.strikes == 1 && game.presses.Pending() < 0 && !game.presses.WalkingUp(), "once it has struck nothing waits for it");
}

void OutOfMana() {
	for (const uint64_t delay : {100, 400, 700}) for (const Command key : {Command::Skill1, Command::Skill6}) {
		Played game;
		game.delay = delay;
		if (delay == 700) game.server.right = game.client.right = game.slots[key == Command::Skill1 ? 0 : 5]; // too slow a server to change hands for
		game.mana = 4;
		game.Press(key);
		game.Run(8000);
		const std::string refused = "Refused " + std::to_string(key == Command::Skill1 ? FireBolt : CorpseExplosion);
		Check(game.said == std::vector<std::string>{refused}, "a held key that casts no more says so, once");
		Check(game.presses.Idle() && !game.presses.Busy(game.strikes) && game.mover == Mover::Nobody, "its hold is over, and the player may walk");
		game.mana = 100;
		const size_t casts = game.casts.size();
		game.Run(2000);
		Check(game.casts.size() == casts && game.presses.Idle(), "held on it does nothing more");
		game.requests.Up(key);
		game.Tap(key);
		game.Run(3000);
		Check(game.said.size() == 1 && game.mana < 100, "pressed again it casts");
	}
	{
		// Walking up to the enemy between two blows, or being hit, is no refusal.
		Played game;
		game.mana = 4;
		game.walking = true;
		game.Press(Command::Skill1);
		game.Run(4000);
		Check(game.said.empty() && !game.presses.Idle(), "a character on its way is waited for");
	}
	{
		// The first cast's own watch has spoken already.
		Played game;
		game.mana = 0;
		game.Press(Command::Skill1);
		game.Run(700);
		++game.refusals;
		game.Run(3000);
		Check(game.said.empty() && game.presses.Idle() && game.mover == Mover::Nobody, "\"Refused\" is not said twice, and ends the hold");
	}
}

// Many random plays, each by its own fixed seed: whatever is pressed and however late the game answers, no cast reaches
// the server while the hand holds another skill, the aura is back or said to be off, and nothing is left held.
void AnyPlay() {
	constexpr uint32_t Plays = 3000;
	for (uint32_t seed = 1; seed <= Plays; ++seed) {
		std::mt19937 random(seed);
		const auto roll = [&](uint32_t below) { return static_cast<uint32_t>(random() % below); };
		Played game;
		game.random = &random;
		constexpr uint64_t Delays[] = {40, 100, 400, 700};
		game.delay = Delays[roll(4)];
		game.jitter = roll(2) ? game.delay / 2 : 0;
		game.local = roll(3) == 0;
		game.deaf = roll(3) == 0;
		game.far = roll(2) ? roll(2000) : 0;
		game.same = roll(2) != 0;
		game.bySkill = roll(3) != 0;
		game.mana = roll(4) ? 1000 : static_cast<int>(roll(6));
		const uint32_t drops = roll(3) ? 0 : 10 + roll(90); // percent
		for (int select = 0; select < 200; ++select) game.refuses.push_back(roll(100) < drops);
		const uint32_t steps = 3 + roll(20);
		for (uint32_t step = 0; step < steps; ++step) {
			const Command key = Play::SkillOf(static_cast<int>(roll(8)));
			switch (roll(10)) {
			case 0: case 1: case 2: game.Tap(key, 16 + roll(120)); break;
			case 3: case 4:         game.Press(key); break;
			case 5: case 6:         game.requests.Up(key); break;
			case 7:                 game.Press(Command::Away); break;
			case 8:                 game.requests.Up(Command::Away); break;
			default:                game.heading = roll(2) ? Position{} : roll(2) ? Position{0, -1} : Position{1, 0}; break;
			}
			if (roll(3)) game.Run(roll(4) ? roll(150) : roll(1500));
		}
		game.requests.ReleaseHolds();
		game.heading = {};
		game.Run(12000);
		int aura = Prayer;
		bool off = false;
		for (const auto& word : game.said) {
			if (word == "99" || word == "115") { aura = std::stoi(word); off = false; }
			else if (word == "Off 99" || word == "Off 115") off = true;
		}
		const auto check = [&](bool fine, const char* what) { if (!fine) Check(false, "play " + std::to_string(seed) + ": " + what); };
		check(game.wrong == 0, "a cast went out while the hand held another skill");
		check(game.presses.Idle() && !game.presses.Busy(game.strikes) && game.mover == Mover::Nobody, "a hold is stuck");
		check(game.client == game.server, "fixture: the client knows what the server has");
		check(off || game.server.right == aura, "the aura was lost in silence");
	}
}

void HeldThroughADeath() {
	Played game;
	game.Press(Command::Skill1);
	game.Run(1000);
	game.dead = true;
	game.Run(100);
	Check(game.presses.Idle() && game.mover == Mover::Nobody && game.said.empty(), "a death ends the fight");
	game.Tap(Command::Skill2);
	Check(game.said.size() == 1 && game.said[0].starts_with("Dead") && game.casts.back().skill == FireBolt, "a key pressed while dead is answered, and casts nothing");
	game.dead = false;
	const size_t before = game.casts.size();
	game.Run(1000);
	Check(game.casts.size() == before, "and a key held through it begins none after it");
}
}

int main() {
	OnePress();
	Directions();
	TwoTaps();
	WalkingUp();
	HardlyShown();
	HeldCasts();
	HandAfterTheCast();
	HopsOfNoUse();
	HandOfTheSlot();
	SomethingToStop();
	WalkingUpIsStillToCast();
	OutOfMana();
	HeldThroughADeath();
	AnyPlay();
	Passed();
}
