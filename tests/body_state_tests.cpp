#include "body_state.h"
#include "native_actions.h"
#include "test_support.h"

// What each of the game's player modes means, and that one reading stands for a whole update.
using namespace D2RAccess;
using namespace D2RAccess::GroundItemLayout;
using BodyState::Body;
using BodyState::BodyOf;

namespace {
NativeActions::MoveState game;
int reads = 0;
}
namespace D2RAccess::NativeActions {
MoveState ReadMoveState() { ++reads; return game; }
}

int main() {
	for (const uint32_t mode : {Attack1, Attack2, Cast, Throw, Kick, Special1, 14u, 15u, Special4, Sequence}) Check(BodyOf(mode) == Body::Acting, "a blow or a cast of its own");
	for (const uint32_t mode : {HitRecovery, Block, KnockedBack}) Check(BodyOf(mode) == Body::Hit, "a blow taken is none given");
	for (const uint32_t mode : {GroundItemLayout::Walk, Run, TownWalk}) Check(BodyOf(mode) == Body::Moving, "walking");
	for (const uint32_t mode : {Neutral, TownNeutral}) Check(BodyOf(mode) == Body::Standing, "standing");
	for (const uint32_t mode : {Death, Dead}) Check(BodyOf(mode) == Body::Down, "dying and dead are down");
	for (uint32_t mode = 0; mode <= KnockedBack; ++mode) {
		Check(BodyOf(mode) != Body::Unknown, "every mode of a player is known");
		Check(BodyState::Busy(BodyOf(mode)) == GroundItemLayout::Busy(mode), "busy is one rule");
		Check((BodyOf(mode) == Body::Acting) == Acts(mode), "and so is acting");
	}
	Check(BodyOf(KnockedBack + 1) == Body::Unknown && !BodyState::Busy(Body::Unknown), "what is no mode says nothing");

	Check(!BodyState::Now().read && BodyState::Now().body == Body::Unknown, "nothing is known before the first look");
	game = {true, Run, 2, (100u << 16) + 0x8000, 200u << 16};
	BodyState::Sample();
	game.mode = Attack1;
	const auto& now = BodyState::Now();
	Check(reads == 1 && now.read && now.body == Body::Moving && now.mode == Run, "one reading serves the whole update");
	Check(now.at.x == 100.5 && now.at.y == 200 && now.pathType == 2 && now.rawX == game.x && now.rawY == game.y, "with the place, in subtiles");
	BodyState::Sample();
	Check(BodyState::Now().body == Body::Acting, "the next update reads anew");
	game.read = false;
	BodyState::Sample();
	Check(!BodyState::Now().read && BodyState::Now().body == Body::Unknown && BodyState::Now().at.x == 0, "what cannot be read leaves nothing of the last");
	Passed();
}
