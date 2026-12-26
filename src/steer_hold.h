#pragma once

#include "back_away.h"
#include "entity_radar.h"
#include "radar.h"
#include "steer_keys.h"

#include <cstdint>
#include <optional>

// What the keys that walk while held keep from one update to the next: who has the character, what was said
// and what is owed. It decides, and reads and orders nothing: steer_service.h brings it plain facts and
// carries out what it answers, so the sequences are unit-tested (tests/steer_hold_tests.cpp). docs/back-away.md
namespace D2RAccess::SteerHold {
using EntityRadar::Entity;
using Radar::Position;
using SteerKeys::Key;
using Keys = SteerKeys::Held::Keys;

// Who has the character as the update stands. Fight: one whose key is held, not a single blow.
enum class Owner : uint8_t { Nobody, Hold, Fight, Other };

// What the character's animation mode means for an order to walk. Busy: in the middle of a blow or a cast, in
// hit recovery, blocking or knocked back, when the game drops one.
enum class Body : uint8_t { Unknown, Standing, Walking, Busy, Down };
Body BodyOf(uint32_t playerMode);

struct Now {
	Owner owner = Owner::Nobody;
	Body body = Body::Unknown;
	bool owes = false; // an order given to the game has yet to show what came of it
	bool casting = false; // a cast was given and is not over: an order to walk would be lost
	uint64_t ms = 0;
	uint64_t session = 0;
	int level = 0;
};

struct Turn {
	enum class Do : uint8_t {
		Nothing,
		LetGo, // the hold's walking ends
		CutFight, // the held fight ends, so that it gives no more casts; the hold's turn comes after the last
		Take,  // the hold has the character from here on
		Look,  // the character is free to act again: the way is looked for at once
	};
	Do what = Do::Nothing;
	bool pressed = false; // Take: the key has just gone down, so it answers for itself
	bool begin = false;   // Take: a hold from the start, not one that resumes
};

// What a held arrow does in this update.
enum class Arrow : uint8_t {
	Wait,     // another key's order, pressed after it, has the character, or a cast or a held fight does
	Step,     // the character is free
	TakeOver, // it was pressed after what is under way, which ends
};

class Hold {
public:
	// ---- who has the character ----
	// The keys down, and those pressed since the last update. The one that has the character now.
	Key Update(Keys down, Keys pressed);
	// Out of play every key is let go of until it is pressed again. True when the hold had the character on its
	// way, which is then to be stopped.
	bool Leave(bool ours);
	// While the arrows have it, before what the other keys begin. `owner` Fight: what an arrow does not end.
	Arrow Arrows(const Now& now);
	// A key that gives an order was pressed: it comes after any arrow already held.
	void Order() { arrow_ = false; }
	// After what the other keys began.
	Turn Take(const Now& now);
	void Drop();
	Key Doing() const { return doing_; }
	// What the character was about at the last Take.
	bool Busy() const { return body_ == Body::Busy; }
	bool Standing() const { return body_ == Body::Standing; }
	// Once after a hold ended that had cut a held fight short.
	bool GaveBack();
	// The character may be walking on an order of the hold's. Stand: it is to stand still; true when that
	// takes stopping it.
	void Ordered() { moving_ = true; }
	bool Stand();

	// ---- what was said ----
	// The hold has said how it ended: nothing more until something changes.
	void End() { over_ = true; }
	bool Over() const { return over_; }
	// A look that could read nothing. True once it has lasted long enough to be told.
	bool Unread(uint64_t now);
	void Seen() { unreadSince_ = 0; }

	// ---- W ----
	// The target chosen now. True when it is another than the one W set out for.
	bool Follow(const Entity& target);
	void Found(const Entity& target) { toward_ = target; } // the same one, as a fresh look has it
	// Its name is still to be said: once for each.
	bool Names();
	// No target is chosen: true when that is to be told. One W had set out for was spoken for by whatever put an
	// end to it, "Used" say, and is not talked over.
	bool Untold() const { return !over_ && !toward_; }
	// `goal`: what is walked up to now, the target or the teleport pad on the way to it. Arriving at
	// each is told.
	SteerKeys::Arrival::Step Near(const Entity& goal, double distance, double reach);

	// ---- S ----
	enum class From : uint8_t {
		Enemies,
		Again,     // enemies, after the hold had ended: it begins anew
		Target,    // no enemy on screen: from the target
		NoEnemies, // nothing to get away from, to be told
		Nothing,   // the same, and told already
	};
	From Flee(bool enemies, const Entity* target);
	// The first thing S says answers the key.
	bool Answers();
	// The game would not walk that way.
	enum class Refusal : uint8_t {
		Round,    // another way is looked for
		Cornered, // there is none: said
		Stand,    // there is none, as was said
	};
	Refusal Refused(Position player, bool newlyShut, uint64_t now);
	void At(Position player);
	bool Waits(uint64_t now) const { return now < waitUntil_; }

private:
	bool Awaits(Key key, const Now& now);
	void Enter(uint64_t session, int level);
	void Begin();

	SteerKeys::Held keys_;
	Keys pressed_;
	Key doing_ = Key::None;
	Key late_ = Key::None; // pressed during a cast, and still to have its turn
	bool arrow_ = false;   // an arrow was pressed, and what was under way has not ended for it yet
	uint64_t session_ = 0;
	int level_ = 0;
	Body body_ = Body::Unknown;
	bool moving_ = false;
	uint64_t owedSince_ = 0; // since when nothing but the outcome of an order is waited for
	bool cutFight_ = false, gaveBack_ = false;
	bool over_ = false;
	uint64_t unreadSince_ = 0;

	std::optional<Entity> toward_; // the target as W set out for it
	bool toName_ = false;
	std::optional<Entity> goal_;  // what is walked up to
	SteerKeys::Arrival arrival_;  // at that

	bool fled_ = false;       // this hold had enemies to get away from
	bool answered_ = false, saidRefused_ = false;
	int refusals_ = 0;
	Position refusedAt_{};
	uint64_t waitUntil_ = 0;
};

// Policy, not game constants.
inline constexpr uint64_t UnreadMs = 2000;  // the world unread for this long is told, as a walk tells it
// S waits no longer than this for an order's outcome: a way out may take five seconds to be refused, too long to
// stand among enemies. Things that answer at all do so sooner.
inline constexpr uint64_t OutcomeMs = 1000;
inline constexpr int MaxRefusals = 3;       // ways the game refuses one after another before S counts as cornered
inline constexpr uint64_t RefusedMs = 2000; // and then it waits this long before it tries again
}
