#pragma once

#include "body_state.h"
#include "entity_model.h"
#include "warp_guard.h"

#include <cstdint>
#include <optional>

// What came of an order given to the game: a use, a pickup, a way out taken, one blow. The game answers
// none of them, so the answer is read off the world, by a sign for each kind of thing. Pure;
// act_watch.h reads the signs and speaks. docs/current-target.md#what-came-of-it
namespace D2RAccess::ActOutcome {
enum class Kind : uint8_t {
	Item,    // it leaves the ground
	Object,  // a chest, shrine, door, seal: the game stops offering it, or it stands open
	Opens,   // a townsperson, the stash: a panel opens
	Way,     // stairs, a portal: the level changes
	Border,  // an area border walked across: the level changes
	Pad,     // a teleport pad: the character jumps
	Corpse,  // it goes
	Strike,  // the character begins a blow or a cast, or another sign of it shows
	NoSign,  // a lever, a well, a waypoint not lit yet: it may answer with nothing that can be read
	Hop,     // a Teleport or a leap: the character is elsewhere. Of no thing, so not from KindOf
};
Kind KindOf(const EntityModel::Entity& entity);

using BodyState::Body;

// One look at the signs. What could not be read is absent, and says nothing.
struct Sight {
	uint64_t now = 0;
	Body body = Body::Unknown;
	bool level = false;  // another level than the order was given in
	bool panel = false;  // a panel is open over play
	bool jumped = false; // the character was elsewhere from one look to the next
	std::optional<bool> moved;   // since a hop was cast
	bool fresh = true;           // the things around were read anew for this look, not kept from the last
	std::optional<bool> there;   // the game still offers it to be used
	bool changed = false;        // it is offered, and is not as it was: a door the other way
	std::optional<bool> ours;    // the item is the player's now
	bool alone = false;          // nobody else is in the game to have taken it
	bool falls = false;          // it is on its way back to the ground: the game would not have it, and threw it down again
	bool dead = false;           // the enemy struck at
	bool struck = false;         // another sign than the body that the blow or cast is out (cast_sign.h)
	bool counted = true;         // the game's own count of skill orders could be read, so that no sign of one means none
};

enum class Answer : uint8_t {
	Waiting,
	Quiet,    // done, and the thing speaks for itself: a panel, an area's name, the sound of a blow
	Used,
	PickedUp,
	Gone,     // off the ground, and not known to be the player's: another may have been first
	Refused,  // no sign in time
	Blocked,  // the same, of a border
	Reached,  // no sign, of a thing that need not give one or could not be read: only that the player got there is sure
	TookOver, // the player opened a menu meanwhile, or died
};

// Whether the thing is done with, so that the next press goes elsewhere. Stairs that only folded open are
// still to be taken, and an enemy struck at stays the target.
bool DoneWith(Kind kind, Answer answer);
// Whether the answer shows that a way out is not being taken after all, so it may be used again (warp_guard.h).
bool FreesWay(Kind kind, Answer answer);
// What to say of a skill cast at the thing from afar. Nobody came up to it, so without a sign from the thing itself the
// cast tells: heard when it is `out`, refused when it is not and the game's count (`counted`) shows that.
Answer OfCast(Answer answer, bool out, bool counted);

// Policy, not game constants. A GUESS each, never measured, unless its line says otherwise.
// No sign for this long, the character standing at it. Signs came after 13 to 251 ms (MEASURED 2026-12-27, alone in the game); a guest may wait longer.
inline constexpr uint64_t RefusedMs = 1000;
// Not before the guard lets go: "Refused" invites another press, and a second warp while a slow level still
// loads closes the game.
inline constexpr uint64_t WayMs = WarpGuard::WaitMs;
inline constexpr uint64_t BorderMs = 3000;  // nothing to guard: walked across, no use is sent. The change took 226 ms (MEASURED 2026-12-27, alone in the game)
inline constexpr uint64_t PadMs = 2000;     // MEASURED 2026-10-02: a pad sent the player 0.25 to 0.6 s after the order
// A hop and the server's answer take well under this. Judged by where the character is, not by the count of skill orders,
// which goes up as the client sends one, before the server refuses the landing (INFERRED for hops).
inline constexpr uint64_t TeleportSettleMs = 1500;
inline constexpr uint64_t LongestMs = 6000; // however long the character is still walking up to it
inline constexpr uint64_t LateMs = 2000;    // after "Refused" a slow connection may still deliver
// From an item's leaving the ground to its being called gone, or the player's with nobody else in the game. A guest hears of
// the two apart, and a full bag has the item back on the ground after 0.65 s (MEASURED 2026-12-30).
inline constexpr uint64_t OwnMs = 1000;
inline constexpr uint64_t PadJumpMs = PadMs + LateMs; // a pad's jump is looked for as long as it could still mend "Refused"
// A single look can miss a thing that is there, and nothing tells a miss from its being gone. So it is missed by this many
// looks after each other, and for this long: two updates alone are 14 ms on a fast screen. GUESS: how long a miss lasts was
// never seen, so this is the time two looks were apart when they came every 100 ms. Taken to the player or thrown back it is
// known without this.
inline constexpr int GoneLooks = 2;
inline constexpr uint64_t GoneMs = 100;

class Watch {
public:
	void Start(Kind kind, uint64_t now);
	// Any answer but Waiting is given once. After Refused only a late Used, PickedUp or Quiet follows.
	Answer Tick(const Sight& sight);
	void Cancel() noexcept { *this = {}; }
	bool Active() const { return phase_ != Phase::Idle; }
	// An answer is still to come: the order was given and nothing was said of it.
	bool Owes() const { return phase_ == Phase::Waiting; }
	Kind What() const { return kind_; }
private:
	enum class Phase : uint8_t { Idle, Waiting, Late };
	Answer Sign(const Sight& sight);
	Answer Refuse(uint64_t now);
	Kind kind_ = Kind::NoSign;
	Phase phase_ = Phase::Idle;
	bool read_ = false; // the sign its kind is known by could be read at all
	bool uncounted_ = false; // a blow's was not: the body alone misses casts, and refuses nothing
	int misses_ = 0; // looks in a row without it
	uint64_t began_ = 0, last_ = 0, stood_ = 0, missedAt_ = 0, goneAt_ = 0, refusedAt_ = 0; // `missedAt_`: the first of those looks
};
}
