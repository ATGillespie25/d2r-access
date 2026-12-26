#include "act_outcome.h"

#include "ground_item_layout.h"

namespace D2RAccess::ActOutcome {
namespace {
uint64_t LimitOf(Kind kind) {
	switch (kind) {
	case Kind::Way:
	case Kind::Border: return WayMs;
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
	return kind == Kind::Way && (answer == Answer::Used || answer == Answer::Refused);
}

void Watch::Start(Kind kind, uint64_t now) {
	*this = {};
	kind_ = kind;
	phase_ = Phase::Waiting;
	began_ = last_ = now;
}

Answer Watch::Sign(const Sight& sight) {
	const bool gone = sight.there && !*sight.there;
	switch (kind_) {
	case Kind::Item:
		if (!gone) return Answer::Waiting;
		if (sight.ours.value_or(false)) return Answer::PickedUp;
		if (!goneAt_) goneAt_ = sight.now;
		return sight.now - goneAt_ >= OwnMs ? Answer::Gone : Answer::Waiting;
	case Kind::Corpse: return gone ? Answer::PickedUp : Answer::Waiting;
	case Kind::Opens:  return sight.panel || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Pad:    return sight.jumped || sight.level ? Answer::Quiet : Answer::Waiting;
	case Kind::Border: return sight.level ? Answer::Quiet : Answer::Waiting;
	// Stairs that lie folded open at the first use and are taken at the next.
	case Kind::Way:    return sight.level ? Answer::Quiet : sight.changed ? Answer::Used : Answer::Waiting;
	case Kind::Strike: return sight.body == Body::Acting || sight.dead ? Answer::Quiet : Answer::Waiting;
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
	const Answer sign = Sign(sight);
	if (phase_ == Phase::Late) {
		// Off the ground by now, but whose it is cannot be told: "Refused" has been said and stands.
		if (sign == Answer::Gone || sight.panel || sight.level || sight.now - refusedAt_ >= LateMs) { Cancel(); return Answer::Waiting; }
		if (sign != Answer::Waiting) Cancel();
		return sign;
	}
	if (sign != Answer::Waiting) { Cancel(); return sign; }
	if (sight.panel || sight.level || sight.body == Body::Down) { Cancel(); return Answer::TookOver; }
	if (goneAt_ || (stood_ < LimitOf(kind_) && sight.now - began_ < LongestMs)) return Answer::Waiting;
	const Kind kind = kind_;
	if (kind == Kind::NoSign) { Cancel(); return Answer::Reached; }
	if ((kind == Kind::Item || kind == Kind::Object || kind == Kind::Corpse || kind == Kind::Strike) && !read_) {
		Cancel();
		return kind == Kind::Strike ? Answer::Quiet : Answer::Reached;
	}
	if (kind_ == Kind::Border) { Cancel(); return Answer::Blocked; }
	phase_ = Phase::Late;
	refusedAt_ = sight.now;
	return Answer::Refused;
}
}
