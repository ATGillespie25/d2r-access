#include "steer_hold.h"

#include "current_target.h"
#include "ground_item_layout.h"

#include <cmath>
#include <utility>

namespace D2RAccess::SteerHold {
namespace {
bool Walks(Key key) { return key == Key::Toward || key == Key::Away; }
}

Body BodyOf(uint32_t mode) {
	using namespace GroundItemLayout;
	if (mode == Death || mode == Dead) return Body::Down;
	if (Busy(mode)) return Body::Busy;
	if (mode == Walk || mode == Run || mode == TownWalk) return Body::Walking;
	return mode == Neutral || mode == TownNeutral ? Body::Standing : Body::Unknown;
}

// ---- who has the character ----

Key Hold::Update(Keys down, Keys pressed) {
	pressed_ = pressed;
	arrow_ = down.arrows && (arrow_ || pressed.arrows);
	keys_.Update(down, pressed);
	return keys_.Current();
}

bool Hold::Leave(bool ours) {
	keys_.Drop();
	doing_ = late_ = Key::None;
	arrow_ = cutFight_ = gaveBack_ = false;
	return std::exchange(moving_, false) && ours;
}

// W's target stayed behind: held on, the key would answer for a place nobody asked about, over the new area's
// name. S goes on, from the start.
void Hold::Enter(uint64_t session, int level) {
	if (session_ == session && level_ == level) return;
	// The level is unknown for a moment in between: that is one change, not two.
	if (level_ && !pressed_.toward) keys_.Drop(Key::Toward);
	session_ = session;
	level_ = level;
	doing_ = Key::None;
	cutFight_ = false; // a held fight ends at the border too
}

// Something else has the character, pressed after this key. It keeps it until what came of its order is known: to
// take over sooner would cancel the outcome, and a stop would cut a border crossing short.
bool Hold::Awaits(Key key, const Now& now) {
	if (now.owner != Owner::Nobody || !now.owes) { owedSince_ = 0; return now.owner != Owner::Nobody; }
	if (!owedSince_) owedSince_ = now.ms;
	return key == Key::Toward || now.ms - owedSince_ < OutcomeMs;
}

Arrow Hold::Arrows(const Now& now) {
	if (now.casting || now.owner == Owner::Fight) return Arrow::Wait;
	const bool pressed = std::exchange(arrow_, false);
	if (!pressed && now.owner != Owner::Hold && Awaits(Key::Arrows, now)) return Arrow::Wait;
	owedSince_ = 0;
	return now.owner == Owner::Nobody ? Arrow::Step : Arrow::TakeOver;
}

Turn Hold::Take(const Now& now) {
	Enter(now.session, now.level);
	const bool ours = now.owner == Owner::Hold;
	const bool freed = std::exchange(body_, now.body) == Body::Busy && now.body != Body::Busy;
	if (now.body == Body::Down) {
		// The death screen speaks for a player who died. What was held or owed does not come back after it.
		keys_.Drop(Key::Toward);
		keys_.Drop(Key::Away);
		doing_ = late_ = Key::None;
		cutFight_ = moving_ = false;
		return {ours ? Turn::Do::LetGo : Turn::Do::Nothing};
	}
	const Key key = keys_.Current();
	if (!Walks(key)) {
		late_ = Key::None;
		if (!ours) moving_ = false; // what walks now is not the hold's to stop
		if (key == Key::None) {
			doing_ = Key::None;
			// Whatever came in between: an arrow, or the act key, which is let finish first.
			if (now.owner == Owner::Fight) cutFight_ = false; // begun anew meanwhile
			else if ((ours || now.owner == Owner::Nobody) && !now.owes) gaveBack_ = std::exchange(cutFight_, false);
		}
		return {ours ? Turn::Do::LetGo : Turn::Do::Nothing};
	}
	const bool pressed = (key == Key::Toward ? pressed_.toward : pressed_.away) || late_ == key;
	if (ours && !pressed && key == doing_) return {freed ? Turn::Do::Look : Turn::Do::Nothing};
	if (!pressed && !ours && Awaits(key, now)) { moving_ = false; return {}; }
	owedSince_ = 0;
	if (now.owner == Owner::Fight) cutFight_ = true;
	// Pressed in the middle of a held fight's blow it answers at once: no order goes out before the end of it.
	const bool seen = pressed && now.owner == Owner::Fight && now.body == Body::Busy;
	if (now.casting && !ours && !seen) {
		if (pressed) late_ = key;
		return {now.owner == Owner::Fight ? Turn::Do::CutFight : Turn::Do::Nothing};
	}
	late_ = Key::None;
	// What was walking is still on its last order: standing still means stopping it.
	moving_ = moving_ || now.owes || (now.owner != Owner::Nobody && !ours);
	const bool begin = pressed || key != doing_;
	if (begin) Begin();
	doing_ = key;
	return {Turn::Do::Take, pressed, begin};
}

void Hold::Drop() {
	keys_.Drop();
	late_ = Key::None;
	arrow_ = cutFight_ = moving_ = false; // who drops it has stopped the character
}

bool Hold::GaveBack() { return std::exchange(gaveBack_, false); }
bool Hold::Stand() { return std::exchange(moving_, false); }

void Hold::Begin() {
	over_ = false;
	unreadSince_ = 0;
	toward_.reset();
	toName_ = false;
	goal_.reset();
	fled_ = answered_ = saidRefused_ = false;
	refusals_ = 0;
	waitUntil_ = 0;
}

// ---- what was said ----

bool Hold::Unread(uint64_t now) {
	if (!unreadSince_) unreadSince_ = now;
	return !over_ && now - unreadSince_ >= UnreadMs;
}

// ---- W ----

bool Hold::Follow(const Entity& target) {
	const bool another = !toward_ || !CurrentTarget::Same(target, *toward_);
	toward_ = target;
	if (another) {
		toName_ = true;
		goal_.reset();
		over_ = false;
	}
	return another;
}

bool Hold::Names() { return std::exchange(toName_, false); }

SteerKeys::Arrival::Step Hold::Near(const Entity& goal, double distance, double reach) {
	if (!goal_ || !CurrentTarget::Same(goal, *goal_)) arrival_ = {};
	goal_ = goal;
	const auto step = arrival_.Look(distance, reach);
	if (step != SteerKeys::Arrival::Step::Walk) Seen(); // no walk follows that could still fail to read the ground
	return step;
}

// ---- S ----

Hold::From Hold::Flee(bool enemies, const Entity* target) {
	if (enemies) {
		fled_ = true;
		return std::exchange(over_, false) ? From::Again : From::Enemies;
	}
	if (over_) return From::Nothing;
	// It backs away from the target, whatever that is. One that began by getting away from enemies ends when
	// they are gone, unless the target is the enemy that was left behind.
	return target && (!fled_ || target->kind == EntityRadar::Kind::Enemy) ? From::Target : From::NoEnemies;
}

bool Hold::Answers() { return !std::exchange(answered_, true); }

Hold::Refusal Hold::Refused(Position player, bool newlyShut, uint64_t now) {
	refusedAt_ = player;
	if (newlyShut && ++refusals_ < MaxRefusals) return Refusal::Round;
	refusals_ = 0;
	waitUntil_ = now + RefusedMs;
	return std::exchange(saidRefused_, true) ? Refusal::Stand : Refusal::Cornered;
}

void Hold::At(Position player) {
	if (std::hypot(player.x - refusedAt_.x, player.y - refusedAt_.y) < BackAway::Course::CorneredAgain) return;
	refusals_ = 0;
	saidRefused_ = false;
}
}
