#pragma once

#include "act_outcome.h"
#include "cast_gate.h"
#include "hand_restore.h"
#include "play_requests.h"
#include "collision_world.h"
#include "skill_cast_plan.h"
#include "skill_turns.h"

#include <cstdint>
#include <optional>
#include <string>

// What a press of a skill key goes through: its skill into a hand, a character free to cast, the cast, the
// repeats while the key is held, and the hand given back. Pure: it asks everything of the game through
// Game, so tests/skill_press_tests.cpp plays the game with a slow server. docs/skill-hotkeys.md
namespace D2RAccess::SkillPress {
using HandRestore::Hand;
using HandRestore::Hands;
using CollisionWorld::Position;

// Policy, not game constants. A GUESS each, never measured, unless its line says otherwise.
inline constexpr uint64_t RepeatMs = 250; // how often a held key gives a cast that is no fight again
inline constexpr uint64_t FreeMs = 2000;  // a cast waits this long for the character to be free for it
// The player's hands, and nothing of the game's: keys played as a pair come 0.1 to 0.2 s apart. While the first walks up to its
// enemy, one that comes later than this is a change of mind. The first's walk and name come before a pair's second key does, or about
// then, so nothing that happens tells the two apart. docs/devlog/2026-12-31-in-play.md
inline constexpr uint64_t PairMs = 250;
inline constexpr uint64_t WalkMs = 8000;  // one blow may take this long to be struck, the walk up to it included, and what waits behind it waits as long
inline constexpr uint64_t DryMs = ActOutcome::RefusedMs; // a held key repeats this long with nothing to show for it
inline constexpr uint64_t SentMs = 500;   // and only while it repeats
static_assert(SentMs > CastGate::UnseenMs, "more than lies between two orders the game refuses");

// What an update reads once.
struct Now {
	uint64_t ms = 0;
	Hands hands;
	bool secondSet = false;
	bool acting = false, busy = false, dead = false; // GroundItemLayout, by the character's mode
	bool still = false;                              // standing with nothing to do: neither walking nor being hit
	Position heading{};                              // the world way the held arrows point, zero for none
	uint64_t taken = 0;                              // how many skill orders the game has taken so far
	bool counted = true;                             // that could be read: else none taken proves nothing
};

// Who has the character.
enum class Mover : uint8_t { Nobody, Steering, Fight, ActBlow, Other }; // ActBlow: the one blow of the act key
// What a cast has come to.
enum class Went : uint8_t {
	Nowhere, // not given, and why was said
	Once,    // given, and held on it is not given again
	Again,   // given, and to be repeated while the key is held
	Fights,  // the fight has it
};
enum class Word : uint8_t {
	Refused,   // the skill, by name
	Empty,     // the slot holds none
	NotTaken,  // the game's own call is not to be had
	Aura,      // the aura a key switched to
	Instead,   // the skill of a key that took the place of one not cast yet
	Dead,      // pressed while the character is dead
};

struct Cast {
	int skill = SkillCastPlan::NoSkill;
	Hand hand = Hand::Left;
	bool inPlace = false, first = true;
	bool away = false; // the key for away was held with it
	Position arrow{};  // the way of the arrows held with it, zero for none
};

class Game {
public:
	virtual ~Game() = default;
	virtual int SkillIn(int slot) = 0; // NoSkill for none
	virtual bool CanSelect() = 0;
	virtual bool Select(int slot) = 0;
	virtual std::optional<Hand> SlotHand(int slot) = 0; // the hand its skill was assigned for
	virtual bool CanHold() = 0;
	virtual bool Hold(Hand hand, int skill) = 0; // puts it there, whether or not it stands in a slot
	virtual Went Give(const Cast& cast) = 0;
	virtual Mover Has() = 0;
	virtual bool WalksUp() = 0;     // the fight is on its way to its enemy
	virtual bool Stuck() = 0;       // at its last look the fight found nothing it could do: no enemy, none in reach, or no world to read
	virtual bool SameEnemy() = 0;   // that enemy is still the one chosen, or none is
	virtual void EndFight(const char* why, bool halt) = 0;
	virtual void Release() = 0;     // the key of the fight came up
	virtual uint64_t Strikes() = 0; // how many blows and casts were given outside of Give
	virtual uint64_t CastMs() = 0;  // how long the cast or blow given last takes, 0 when that is not known
	virtual uint64_t SentAt() = 0;  // and when it went out
	virtual void Counted() = 0;     // a press has cast
	virtual unsigned Refusals() = 0; // how many times the player heard "Refused" for a cast that did not show, or that a hop moved them nowhere
	virtual bool GaveBack() = 0;     // a key that walks has given the character back
	virtual void Say(Word word, int skill) = 0;
	virtual void SayLost(Hand hand, int skill, int holds) = 0; // `hand` was not given `skill` back, and goes on with `holds`
	virtual void Note(const std::string& line) = 0;
};

class Presses {
public:
	void Clear() { *this = {}; turns_.Drop(); }
	// What is held does nothing more until it is pressed again.
	void Drop();
	// Every update in play. `tried`: a slot tapped from the console, -1 for none.
	void Tick(Game& game, const Now& now, Play::Requests& requests, int tried = -1);
	// Every update out of play. `listed`: whose list of skills is open.
	void Rest(Game& game, const Now& now, Play::Requests& requests, std::optional<Hand> listed);

	// A cast is under way or on its way. `strikes`: Game::Strikes as it is now. One given since the last update is
	// under way too, though the gate hears of it only at the next.
	bool Busy(uint64_t strikes) const { return Casting(strikes) || phase_ == Phase::Repeating; }
	// The same without a key held on that has yet to cast again: the game would refuse another order now.
	bool Casting(uint64_t strikes) const { return gate_.Shut() || seen_.value_or(strikes) != strikes; }
	// No press is under way, none is waiting its turn: the stop key has nothing of theirs to stop.
	bool Idle() const { return phase_ == Phase::Idle && !waiting_; }
	// The slot of a press that has yet to cast, one in the line included; -1 for none.
	int Pending() const {
		if (waiting_) return Play::SkillSlot(waiting_->key.command);
		return Uncast() ? press_.slot : -1;
	}
	// The press under way was walking up to its enemy at the last update.
	bool WalkingUp() const { return walks_ && Uncast(); }
	// Nor can it cast as things stand (CantCast), and no other skill key takes over.
	bool Stuck() const { return stuck_ && Uncast() && !waiting_; }
	// The same for want of its hand alone, which nothing has said yet.
	bool HandOverdue() const { return Stuck() && phase_ == Phase::Selecting; }
	uint64_t PressedAt() const { return pressedAt_; } // when the last press was
	// How many presses were taken so far.
	uint64_t Taken() const { return pressed_; }
	bool Owes(Hand hand) const { return restore_.Owes(now_.secondSet, hand); }
	// A hand is on its way back, or the game may be asked for it: not while the player is dead or in a menu.
	bool Restoring() const { return restore_.Unanswered() || (mayRestore_ && (Owes(Hand::Left) || Owes(Hand::Right))); }
	void Chosen(int skill) { restore_.Chosen(now_.secondSet, skill); }

private:
	// What the key pressed last is at.
	enum class Phase : uint8_t {
		Idle,
		Selecting, // the hand does not hold its skill yet
		Waiting,   // it does, and the character is not free yet
		Fighting,  // the fight has it
		Repeating, // cast, and cast again while the key is held
	};
	struct Press {
		Play::HeldPress key;
		int slot = -1, skill = SkillCastPlan::NoSkill;
		Hand hand = Hand::Left;
		bool overdue = false; // the hand did not come in the time the game's answers take
		bool again = false;   // the hand was lost once already, and asked for again
		bool resumed = false; // it goes on after a later key came up
		bool cast = false;    // its first cast is out
		bool turned = false;  // a direction went with it, and none is held any more
		uint64_t since = 0, next = 0;
		unsigned refusals = 0; // Game::Refusals before its first cast
		int given = 0;             // casts and blows so far
		uint64_t sent = 0, dry = 0; // when the last went out, and how long the character has only stood since one went unseen
	};

	void Look(const Now& now, const Play::Requests& requests);
	void Given(Game& game, bool ours);
	void Finish();
	void Refuse(Game& game, int skill, const char* why);
	// A press waiting for the one before it to cast.
	struct Waiting { Play::HeldPress key; uint64_t pressed = 0, since = 0; }; // `since`: the press before it walks no more

	void Pressed(Game& game, const Play::Requests& requests, const Play::HeldPress& key);
	bool Walks(Game& game) const { return Uncast() && phase_ == Phase::Fighting && game.Has() == Mover::Fight && game.WalksUp(); }
	bool CantCast(Game& game) const;
	bool Rethought(Game& game, const Play::HeldPress& key, uint64_t before) const;
	void Instead(Game& game, const Play::Requests& requests, const Play::HeldPress& dropped, const Play::HeldPress& key);
	bool Uncast() const { return phase_ != Phase::Idle && press_.given == 0; }
	void NextInLine(Game& game, const Play::Requests& requests);
	void Start(Game& game, const Play::HeldPress& key, uint64_t since, bool resumed);
	void Select(Game& game);
	bool Holds(Game& game);
	void Point(const Play::Requests& requests);
	bool LostItsWay() const;
	bool RunsDry();
	void Give(Game& game, const Play::Requests& requests, bool first);
	void GiveBack(Game& game, bool may); // not before the last cast is over, whatever `may` says
	void Step(Game& game, const Play::Requests& requests);

	SkillCastPlan::Plan plan_;
	HandRestore::Restore restore_;
	CastGate::Gate gate_;
	SkillTurns::Turns turns_;
	Phase phase_ = Phase::Idle;
	Press press_;
	std::optional<Waiting> waiting_;
	uint64_t pressed_ = 0, pressedAt_ = 0; // how many presses, and when the last was
	Now now_;
	uint64_t last_ = 0;            // the update before this one
	bool walks_ = false;           // WalkingUp
	bool stuck_ = false;           // Stuck
	bool took_ = false;            // the game has taken a skill order since that one
	bool mayRestore_ = false;      // at the last GiveBack
	bool cut_ = false;             // a key that walks took the character from a held one, and has yet to give it back
	std::optional<uint64_t> seen_; // how many of Game::Strikes the gate has heard of
	std::optional<Hand> listed_;
};
}
