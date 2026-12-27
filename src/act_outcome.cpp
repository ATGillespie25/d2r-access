#include "act_outcome.h"

#include "ground_item_layout.h"

namespace D2RAccess::ActOutcome {
namespace {
uint64_t LimitOf(Kind kind) {
	switch (kind) {
	case Kind::Way:    return WayMs;
	case Kind::Border: return BorderMs;
	case Kind::Pad:    return PadMs;
	default:           return RefusedMs;
	}
}
}

Kind KindOf(const EntityRadar::Entity& entity) {
	using EntityRadar::Category;
	using Generated::DoorSound;
	if (entity.padClass) return Kind::Pad;
	if (entity.category == Category::Stash) return Kind::Opens;
	// Whether the first touch, which lights it, also opens its panel is not measured.
	if (entity.category == Category::Waypoint) return Kind::NoSign;
	switch (entity.kind) {
	case EntityRadar::Kind::Enemy:  return Kind::Strike;
	case EntityRadar::Kind::Npc:    return Kind::Opens;
	case EntityRadar::Kind::Item:   return Kind::Item;
	case EntityRadar::Kind::Corpse: return Kind::Corpse;
	case EntityRadar::Kind::Exit:   return entity.unit == EntityRadar::Entity::NoUnit ? Kind::Border : Kind::Way;
	default: break;
	}
	// A well may be drunk from again, and looks no different for it.
	if (entity.well) return Kind::NoSign;
	const bool door = entity.shutDoor != DoorSound::None || entity.openedDoor != DoorSound::None || entity.secretDoor;
	return entity.container || door || entity.seal || entity.cairnStone || entity.unreadTome || entity.category == Category::Shrine
		? Kind::Object : Kind::NoSign;
}

Body BodyOf(uint32_t playerMode) {
	using namespace GroundItemLayout;
	if (Acts(playerMode)) return Body::Acting;
	if (playerMode == Walk || playerMode == Run || playerMode == TownWalk) return Body::Moving;
	if (playerMode == Death || playerMode == Dead) return Body::Down;
	return playerMode <= KnockedBack ? Body::Still : Body::Unknown;
}

bool DoneWith(Kind kind, Answer answer) {
	if (kind == Kind::Strike || (kind == Kind::Way && answer == Answer::Used)) return false;
	return answer == Answer::Quiet || answer == Answer::Used || answer == Answer::PickedUp || answer == Answer::Gone;
}

bool FreesWay(Kind kind, Answer answer) {
	return kind == Kind::Way && answer == Answer::Used;
}

Answer OfCast(Answer answer, bool out, bool counted) {
	return answer != Answer::Reached ? answer : out || !counted ? Answer::Quiet : Answer::Refused;
}

void Watch::Start(Kind kind, uint64_t now) {
	*this = {};
	kind_ = kind;
	phase_ = Phase::Waiting;
	began_ = last_ = now;
}

Answer Watch::Sign(const Sight& sight) {
	const bool missed = sight.there && !*sight.there;
	const bool gone = missed && misses_ >= GoneLooks;
	switch (kind_) {
	case Kind::Item:
		if (!missed) return Answer::Waiting;
		if (sight.ours.value_or(false) || (gone && sight.alone)) return Answer::PickedUp;
		if (!goneAt_) goneAt_ = sight.now;
		return gone && sight.now - goneAt_ >= OwnMs ? Answer::Gone : Answer::Waiting;
	case Kind::Corpse: return gone ? Answer::PickedUp : Answer::Waiting;
	case Kind::Opens:  return sight.panel || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Pad:    return sight.jumped || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Border: return sight.level ? Answer::Quiet : Answer::Waiting;
	// Stairs that lie folded open at the first use and are taken at the next.
	case Kind::Way:    return sight.level ? Answer::Quiet : sight.changed ? Answer::Used : Answer::Waiting;
	case Kind::Strike: return sight.body == Body::Acting || sight.struck || sight.dead ? Answer::Quiet : Answer::Waiting;
	case Kind::Object:
	case Kind::NoSign: return sight.panel || sight.level ? Answer::Quiet : gone || sight.changed ? Answer::Used : Answer::Waiting;
	}
	return Answer::Waiting;
}

Answer Watch::Tick(const Sight& sight) {
	if (phase_ == Phase::Idle) return Answer::Waiting;
	// The game walks up by itself before it acts: what counts is the time not spent walking.
	if (sight.body != Body::Moving) stood_ += sight.now - last_;
	last_ = sight.now;
	read_ = read_ || (kind_ == Kind::Strike ? sight.body != Body::Unknown : sight.there.has_value());
	uncounted_ = uncounted_ || !sight.counted;
	if (sight.fresh && sight.there) misses_ = *sight.there ? 0 : misses_ + 1;
	if (sight.there.value_or(false)) goneAt_ = 0;
	const Answer sign = Sign(sight);
	if (phase_ == Phase::Late) {
		// Off the ground by now, but whose it is cannot be told: "Refused" has been said and stands.
		if (sign == Answer::Gone || sight.panel || sight.level || sight.now - refusedAt_ >= LateMs) { Cancel(); return Answer::Waiting; }
		if (sign != Answer::Waiting) Cancel();
		return sign;
	}
	if (sign != Answer::Waiting) { Cancel(); return sign; }
	if (sight.panel || sight.level || sight.body == Body::Down) { Cancel(); return Answer::TookOver; }
	// Off the ground, it has its time to turn up among the player's, though the ground can't be read again.
	const bool longest = sight.now - began_ >= LongestMs;
	if (goneAt_ ? !longest || sight.now - goneAt_ < OwnMs : !longest && stood_ < LimitOf(kind_)) return Answer::Waiting;
	const Kind kind = kind_;
	if (kind == Kind::NoSign || goneAt_) { Cancel(); return Answer::Reached; }
	if (((kind == Kind::Item || kind == Kind::Object || kind == Kind::Corpse || kind == Kind::Strike) && !read_)
		|| (kind == Kind::Strike && uncounted_)) {
		Cancel();
		return kind == Kind::Strike ? Answer::Quiet : Answer::Reached;
	}
	if (kind_ == Kind::Border) { Cancel(); return Answer::Blocked; }
	phase_ = Phase::Late;
	refusedAt_ = sight.now;
	return Answer::Refused;
}
}
