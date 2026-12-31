#pragma once

#include "ground_item_layout.h"
#include "collision_world.h"

#include <cstdint>

// What the character is about, read once at the start of an update: whatever that update decides goes by the same
// answer. A cast hardly shows here (cast_sign.h): whether one is under way is SkillKeyService::Busy's to say.
namespace D2RAccess::BodyState {
enum class Body : uint8_t {
	Unknown,  // not read, or no mode of a player's
	Standing,
	Moving,
	Acting,   // in the middle of a blow, a throw or a cast of its own
	Hit,      // hit recovery, blocking, knocked back
	Down,     // dying or dead
};

constexpr Body BodyOf(uint32_t playerMode) {
	using namespace GroundItemLayout;
	if (Acts(playerMode)) return Body::Acting;
	switch (playerMode) {
	case Death: case Dead: return Body::Down;
	case Walk: case Run: case TownWalk: return Body::Moving;
	case Neutral: case TownNeutral: return Body::Standing;
	case HitRecovery: case Block: case KnockedBack: return Body::Hit;
	default: return Body::Unknown;
	}
}
// The game drops an order given now, to walk or to act, and gives no word of it (GroundItemLayout::Busy).
constexpr bool Busy(Body body) { return body == Body::Acting || body == Body::Hit || body == Body::Down; }

struct Reading {
	bool read = false; // else the rest is empty and `body` Unknown
	Body body = Body::Unknown;
	CollisionWorld::Position at; // in collision subtiles
	uint32_t mode = 0, pathType = 0, rawX = 0, rawY = 0; // as the game keeps them (NativeActions::MoveState), for the log
};

// Once an update, before anything in it asks. UI thread only.
void Sample();
// The player died, and the game still has the character falling: it takes no key and no click on the death screen before the
// character lies there (docs/engine-facts.md#dying).
inline bool Falls(const Reading& body) { return body.read && body.body == Body::Down && body.mode != GroundItemLayout::Dead; }
// As that update began: an order given since does not show yet.
const Reading& Now();
}
