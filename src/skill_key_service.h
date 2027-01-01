#pragma once

#include "native_actions.h"
#include "play_lifecycle.h"
#include "play_requests.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The eight skill keys: puts a slot's skill into its hand, casts it once the hand holds it, goes on while
// the key is held, and gives the hand back what it held. It knows no key: Command::Skill1 to Skill8 are
// held by whatever device holds them. UI thread only, unless said. docs/skill-hotkeys.md
namespace D2RAccess::SkillKeyService {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
void Clear() noexcept;
// What a key of an empty slot says.
void SayEmpty();

// Every update in play, after the target was chosen and before the keys that walk take the character.
// `heading`: the world way the held arrows point, zero for none.
void Tick(const Lifecycle& state, Play::Requests& requests, CollisionWorld::Position heading, uint64_t now);
// Every update out of play: what is held does nothing more until it is pressed again.
void Rest(const Lifecycle& state, Play::Requests& requests, uint64_t now);
// The stop key, another level, or an order that waited long enough: the same. A press that has yet to cast never will,
// and is logged with `reason`, one of docs/speech-design.md, section 7.
void Drop(const char* reason);
// An order takes the place of the press that has yet to cast. Refused when its hand did not come, else as Drop.
void GiveWay();
// What an order after a skill key goes by (waiting_order.h).
struct Uncast {
	bool any = false;     // a press has yet to cast
	bool walks = false;   // and walks up to its enemy
	bool stuck = false;   // or can't cast as things stand
	uint64_t pressed = 0; // when a skill key was last pressed
};
Uncast Pending();
// A press was taken since the last time this was asked.
bool TookPress();

// A cast was given and is not over: a key that walks waits for it.
bool Busy();
// A blow or a cast is under way, whether its key is still held or not.
bool Casting();
// No press is being answered: none goes on while its key is held, none waits to be cast.
bool Idle();
// A hand is still to be given back what it held.
bool Restoring();
// The hand still holds what a skill key put there: a blow of its own skill waits.
bool Owes(NativeActions::Hand hand);
// A key of the game's own put `skill` into a hand: it stays there.
void Chosen(int skill);
// One tap of a slot's key, 0 to 7, for the console. Any thread.
void Try(int slot);
}
