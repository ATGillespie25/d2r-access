#include "skill_press.h"
#include "skill_facts.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <deque>
#include <string>
#include <vector>

// The skill keys against a game played here: a server that answers in order after `delay` ms, or not at all.
using namespace D2RAccess;
using namespace SkillPress;
using Play::Command;
using SkillCastPlan::NoSkill;

namespace {
constexpr int Attack = 0, FireBolt = 36, FrozenArmor = 40, Teleport = 54, Prayer = 99, Vigor = 115;
constexpr uint64_t Step = 16, BlowMs = 300, StrikeMs = 400;

struct Played final : Game {
	struct Sent { uint64_t arrives = 0; int slot = -1, skill = NoSkill; Hand hand = Hand::Left; };
	struct Shown { uint64_t at = 0; int slot = -1; bool blow = false; };

	Presses presses;
	Play::Requests requests;
	uint64_t ms = 1000, delay = 100;
	bool local = false;                 // the client's own hand changes at once, not with the answer
	std::array<int, 16> slots{};
	std::array<Hand, 16> goes{};
	Hands server{Attack, Prayer}, client = server;
	Position heading{};
	std::deque<Sent> toServer;
	std::deque<Shown> toClient;
	std::vector<Cast> casts;
	std::vector<std::string> said;
	std::vector<bool> refuses;          // one for each Select to come: the server drops it
	size_t selects = 0;
	int wrong = 0;                      // casts that reached the server while the hand held another skill
	uint64_t actingTill = 0, strikes = 0, nextStrike = 0;
	Mover mover = Mover::Nobody;
	bool dead = false, struck = false, owed = false;
	Cast fight;
	unsigned refusals = 0;

	Played() {
		slots.fill(NoSkill);
		slots[0] = FireBolt;
		slots[1] = FrozenArmor;
		slots[2] = Prayer;
		slots[3] = Vigor;
		slots[4] = Teleport;
		goes.fill(Hand::Right);
	}

	int SkillIn(int slot) override { return slots[static_cast<size_t>(slot)]; }
	bool CanSelect() override { return true; }
	bool Select(int slot) override {
		const bool dropped = selects < refuses.size() && refuses[selects];
		++selects;
		if (dropped) return true;
		toServer.push_back({ms + delay / 2, slot});
		if (local) client.Of(goes[static_cast<size_t>(slot)]) = slots[static_cast<size_t>(slot)];
		return true;
	}
	void Order(const Cast& cast) {
		casts.push_back(cast);
		toServer.push_back({ms + delay / 2, -1, cast.skill, cast.hand});
	}
	Went Give(const Cast& cast) override {
		if (SkillFacts::Fights(cast.skill)) {
			fight = cast;
			mover = Mover::Fight;
			struck = owed = false;
			return Went::Fights;
		}
		Order(cast);
		return SkillFacts::MovesPlayer(cast.skill) ? Went::Again : Went::Once;
	}
	Mover Has() override { return mover; }
	void EndFight(const char*, bool) override { mover = Mover::Nobody; }
	void Release() override { if (struck) mover = Mover::Nobody; else owed = true; }
	uint64_t Strikes() override { return strikes; }
	void Counted() override {}
	unsigned Refusals() override { return refusals; }
	bool TakeStill() override { return false; }
	bool GaveBack() override { return false; }
	void Say(Word word, int skill) override {
		static constexpr const char* Words[] = {"Refused ", "Empty ", "Not taken ", "", "Off "};
		said.push_back(Words[static_cast<size_t>(word)] + std::to_string(skill));
	}
	void Note(const std::string&) override {}

	bool Acting() const { return ms < actingTill; }
	void Serve() {
		while (!toServer.empty() && toServer.front().arrives <= ms) {
			const Sent sent = toServer.front();
			toServer.pop_front();
			const uint64_t back = sent.arrives + (delay - delay / 2);
			if (sent.slot >= 0) {
				server.Of(goes[static_cast<size_t>(sent.slot)]) = slots[static_cast<size_t>(sent.slot)];
				toClient.push_back({back, sent.slot});
			} else {
				wrong += !SkillFacts::Same(server.Of(sent.hand), sent.skill);
				toClient.push_back({back, -1, true});
			}
		}
		while (!toClient.empty() && toClient.front().at <= ms) {
			const Shown shown = toClient.front();
			toClient.pop_front();
			if (shown.blow) actingTill = ms + BlowMs;
			else client.Of(goes[static_cast<size_t>(shown.slot)]) = slots[static_cast<size_t>(shown.slot)];
		}
	}
	void Update() {
		ms += Step;
		Serve();
		presses.Tick(*this, {.ms = ms, .hands = client, .acting = Acting(), .busy = Acting(), .dead = dead, .heading = heading}, requests);
		if (mover == Mover::Fight && !Acting() && ms >= nextStrike) {
			Order(fight);
			++strikes;
			Check(presses.Busy(strikes), "a blow just given holds the keys that walk, before the next update hears of it");
			nextStrike = ms + StrikeMs;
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

void HeldThroughADeath() {
	Played game;
	game.Press(Command::Skill1);
	game.Run(1000);
	game.dead = true;
	game.Run(100);
	Check(game.presses.Idle() && game.mover == Mover::Nobody, "a death ends the fight");
	game.dead = false;
	const size_t before = game.casts.size();
	game.Run(1000);
	Check(game.casts.size() == before, "and a key held through it begins none after it");
}
}

int main() {
	OnePress();
	Directions();
	HeldThroughADeath();
	Passed();
}
