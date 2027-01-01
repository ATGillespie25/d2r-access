#pragma once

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
constexpr uint64_t Step = 16, SlowStep = 143, BlowMs = 300, ServerMs = 40; // an update at 60 a second, and at 7 as in the background runs

struct Played final : Game {
	struct Sent { uint64_t arrives = 0; int skill = NoSkill; Hand hand = Hand::Left; bool held = false; };
	struct Shown { uint64_t at = 0; int skill = NoSkill; Hand hand = Hand::Left; bool blow = false; };

	Presses presses;
	Play::Requests requests;
	uint64_t ms = 1000, delay = 100, step = Step;
	// The client's own hand changes at once and no answer changes it again. The other way, it changes with the answer.
	// Which of the two D2R does is still to be seen (docs/live-checks/fighting.md).
	bool local = false;
	std::array<int, 16> slots{};
	std::array<Hand, 16> goes{};
	Hands server{Attack, Prayer}, client = server;
	Position heading{};
	std::deque<Sent> toServer;
	std::deque<Shown> toClient;
	std::vector<Cast> casts;
	std::vector<uint64_t> castAt; // when each went out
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
	bool helpless = false;              // the fight finds nothing it can do: no enemy in reach, say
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
		castAt.push_back(ms);
		taken += castMs != 0;
		if (castMs && shows) actingTill = ms + step + 1;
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
	bool WalksUp() override { return mover == Mover::Fight && !helpless && ms < thereAt; }
	bool Stuck() override { return mover == Mover::Fight && helpless; }
	bool SameEnemy() override { return same; }
	void EndFight(const char*, bool) override { mover = Mover::Nobody; }
	void Release() override { if (struck || helpless) mover = Mover::Nobody; else owed = true; }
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
		ms += step;
		Serve();
		presses.Tick(*this, {.ms = ms, .hands = client, .acting = Acting(), .busy = Acting() || ms < hurtTill, .dead = dead, .still = !Acting() && !walking, .heading = heading, .taken = taken}, requests);
		if (mover == Mover::Fight && !helpless && ms >= thereAt && ms >= hurtTill && !Acting() && !presses.Busy(strikes)) { // as CombatService::Fight is told
			Order(fight);
			++strikes;
			Check(presses.Busy(strikes), "a blow just given holds the keys that walk, before the next update hears of it");
			struck = true;
			if (owed) mover = Mover::Nobody;
		}
	}
	// Up to the update that finds a key gone down at `at`.
	void Until(uint64_t at) { while (ms + step < at) Update(); }
	void Run(uint64_t length) { for (const uint64_t end = ms + length; ms < end;) Update(); }
	void Press(Command command) { if (requests.Down(command, 0)) requests.Begin(command, false, heading); }
	void Strike(Command command) {
		Press(command);
		requests.Up(command);
	}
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
}
