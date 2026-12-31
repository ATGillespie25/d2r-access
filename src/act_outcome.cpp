#include "act_outcome.h"

namespace D2RAccess::ActOutcome {
namespace {
uint64_t LimitOf(Kind kind) {
	switch (kind) {
	case Kind::Way:    return WayMs;
	case Kind::Border: return BorderMs;
	case Kind::Pad:    return PadMs;
	case Kind::Hop:    return TeleportSettleMs;
	default:           return RefusedMs;
	}
}
}

Kind KindOf(const EntityModel::Entity& entity) {
	using EntityModel::Category;
	using Generated::DoorSound;
	if (entity.padClass) return Kind::Pad;
	if (entity.category == Category::Stash) return Kind::Opens;
	// Whether the first touch, which lights it, also opens its panel is not measured.
	if (entity.category == Category::Waypoint) return Kind::NoSign;
	switch (entity.kind) {
	case EntityModel::Kind::Enemy:  return Kind::Strike;
	case EntityModel::Kind::Npc:    return Kind::Opens;
	case EntityModel::Kind::Item:   return Kind::Item;
	case EntityModel::Kind::Corpse: return Kind::Corpse;
	case EntityModel::Kind::Exit:   return entity.unit == EntityModel::Entity::NoUnit ? Kind::Border : Kind::Way;
	default: break;
	}
	// A well may be drunk from again, and looks no different for it.
	if (entity.well) return Kind::NoSign;
	const bool door = entity.shutDoor != DoorSound::None || entity.openedDoor != DoorSound::None || entity.secretDoor;
	return entity.container || door || entity.seal || entity.cairnStone || entity.unreadTome || entity.category == Category::Shrine
		? Kind::Object : Kind::NoSign;
}

bool DoneWith(Kind kind, Answer answer) {
	if (kind == Kind::Strike || kind == Kind::Hop || (kind == Kind::Way && answer == Answer::Used)) return false;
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
	const bool missed = sight.there && !*sight.there && !sight.falls;
	const bool gone = missed && misses_ >= GoneLooks && sight.now - missedAt_ >= GoneMs;
	switch (kind_) {
	case Kind::Item:
		if (!missed) return Answer::Waiting;
		if (sight.ours.value_or(false)) return Answer::PickedUp;
		if (!goneAt_) goneAt_ = sight.now;
		return !gone || sight.now - goneAt_ < OwnMs ? Answer::Waiting : sight.alone ? Answer::PickedUp : Answer::Gone;
	case Kind::Corpse: return gone ? Answer::PickedUp : Answer::Waiting;
	case Kind::Opens:  return sight.panel || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Pad:    return sight.jumped || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Hop:    return sight.level || sight.moved.value_or(false) ? Answer::Quiet : Answer::Waiting;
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
	// The game walks up by itself before it acts, except for a hop: what counts is the time not spent walking.
	if (sight.body != Body::Moving || kind_ == Kind::Hop) stood_ += sight.now - last_;
	last_ = sight.now;
	read_ = read_ || (kind_ == Kind::Strike ? sight.body != Body::Unknown : kind_ == Kind::Hop ? sight.moved.has_value() : sight.there.has_value());
	uncounted_ = uncounted_ || !sight.counted;
	const bool lies = sight.there.value_or(false) || sight.falls;
	if (sight.fresh && sight.there) {
		misses_ = lies ? 0 : misses_ + 1;
		if (misses_ == 1) missedAt_ = sight.now;
	}
	if (lies) goneAt_ = 0;
	const Answer sign = Sign(sight);
	if (phase_ == Phase::Late) {
		// Off the ground by now, but whose it is cannot be told: "Refused" has been said and stands.
		if (sign == Answer::Gone || sight.panel || sight.level || sight.now - refusedAt_ >= LateMs) { Cancel(); return Answer::Waiting; }
		if (sign != Answer::Waiting) Cancel();
		return sign;
	}
	if (sign != Answer::Waiting) { Cancel(); return sign; }
	if (kind_ == Kind::Item && sight.falls) return Refuse(sight.now);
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
	if (kind == Kind::Border) { Cancel(); return Answer::Blocked; }
	if (kind == Kind::Hop) { const bool read = read_; Cancel(); return read ? Answer::Refused : Answer::Quiet; }
	return Refuse(sight.now);
}

Answer Watch::Refuse(uint64_t now) {
	phase_ = Phase::Late;
	refusedAt_ = now;
	return Answer::Refused;
}
}
