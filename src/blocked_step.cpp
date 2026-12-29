#include "blocked_step.h"

#include <cmath>

namespace D2RAccess::BlockedStep {
Say Watch::See(const Look& look) {
	// The floor of an area just come into is still loading: its first look proves no wall.
	const bool entered = look.level != level_ || look.session != session_;
	level_ = look.level;
	session_ = look.session;
	// A turn is a key press too, or a key let go.
	if (entered || look.heading.x != heading_.x || look.heading.y != heading_.y) said_ = stepped_ = false;
	heading_ = look.heading;
	if (look.step) { stepped_ = true; return Say::Nothing; }
	if (entered || look.quiet) return Say::Nothing;
	if (said_ && std::hypot(look.player.x - at_.x, look.player.y - at_.y) < AnotherWall) return Say::Nothing;
	const auto say = stepped_ ? Say::News : Say::Answer;
	said_ = true;
	stepped_ = false;
	at_ = look.player;
	return say;
}

void Watch::Release() { said_ = stepped_ = false; }
}
