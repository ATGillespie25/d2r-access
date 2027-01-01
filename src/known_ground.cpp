#include "known_ground.h"

#include <algorithm>
#include <cmath>

namespace D2RAccess::KnownGround {
bool OnScreen(Position centre, const NativeRooms::Bounds& room, const CombatTarget::Screen& screen) {
	// Offsets of the room's first and last cells from the centre of the screen.
	const double x0 = room.minX - centre.x, x1 = room.maxX - 1 - centre.x;
	const double y0 = room.minY - centre.y, y1 = room.maxY - 1 - centre.y;
	if (x1 < x0 || y1 < y0) return false;
	// Two boxes, one turned against the other, meet unless they are apart along an axis of either.
	// The screen spans |x - y| <= halfWidth and |x + y| <= halfHeight, so half their sum each way.
	const double reach = (screen.halfWidth + screen.halfHeight) / 2;
	return x0 <= reach && x1 >= -reach && y0 <= reach && y1 >= -reach
		&& x0 - y1 <= screen.halfWidth && x1 - y0 >= -screen.halfWidth
		&& x0 + y0 <= screen.halfHeight && x1 + y1 >= -screen.halfHeight;
}

bool Touch(Position centre, const std::vector<Room>& rooms, Ids& touched, const CombatTarget::Screen& screen) {
	bool added = false;
	for (const auto& room : rooms)
		if (OnScreen(centre, NativeRooms::Subtiles(room), screen)) added = touched.insert(room.id).second || added;
	return added;
}

double Away(Position place, const NativeRooms::Bounds& room) {
	const double dx = std::max({room.minX - place.x, place.x - (room.maxX - 1), 0.0});
	const double dy = std::max({room.minY - place.y, place.y - (room.maxY - 1), 0.0});
	return std::hypot(dx, dy);
}

void Add(const Place& place, const std::vector<Room>& rooms, Ids& known) {
	if (place.room) {
		if (std::any_of(rooms.begin(), rooms.end(), [&](const Room& room) { return room.id == place.room; })) known.insert(place.room);
		return;
	}
	if (const size_t holding = NativeRooms::Containing(rooms, place.at); holding != NativeRooms::None) {
		known.insert(rooms[holding].id);
		return;
	}
	const Room* nearest = nullptr;
	double best = 0;
	for (const auto& room : rooms) {
		const double away = Away(place.at, NativeRooms::Subtiles(room));
		if (nearest ? away >= best : away > place.margin) continue;
		nearest = &room;
		best = away;
	}
	if (nearest) known.insert(nearest->id);
}

void AddLandings(const std::vector<LevelRoute::Link>& links, const std::vector<Room>& rooms, Ids& known) {
	const auto holding = [&](const LevelRoute::Pad& pad) {
		return NativeRooms::Containing(rooms, {static_cast<double>(pad.x), static_cast<double>(pad.y)});
	};
	Ids landings;
	for (const auto& link : links) {
		const size_t from = holding(link.from), to = holding(link.to);
		if (from != NativeRooms::None && to != NativeRooms::None && known.contains(rooms[from].id)) landings.insert(rooms[to].id);
	}
	known.merge(landings);
}

Verdict Judge(const Facts& facts, const std::vector<Room>& rooms, Position player) {
	if (facts.walksUnseen) return Verdict::WalksUnseen;
	if (facts.retreat) return Verdict::Retreat;
	if (facts.shown) return Verdict::Shown;
	if (rooms.empty()) return Verdict::NoRooms;
	if (NativeRooms::Containing(rooms, player) == NativeRooms::None) return Verdict::OffRooms;
	return facts.record ? Verdict::Limited : Verdict::NoRecord;
}

const char* Name(Verdict verdict) {
	switch (verdict) {
	case Verdict::Limited:     return "limited to known ground";
	case Verdict::WalksUnseen: return "walk-unseen is on";
	case Verdict::Retreat:     return "a retreat";
	case Verdict::Shown:       return "a town, or a level only passed through";
	case Verdict::NoRooms:     return "the level's rooms could not be read";
	case Verdict::OffRooms:    return "the player is in none of the level's rooms";
	case Verdict::NoRecord:    return "the explored rooms could not be read";
	case Verdict::NoMap:       return "the level's map is not kept";
	case Verdict::AllKnown:    return "every room is known";
	}
	return "";
}

bool Failed(Verdict verdict) {
	return verdict == Verdict::NoRooms || verdict == Verdict::OffRooms || verdict == Verdict::NoRecord || verdict == Verdict::NoMap;
}

std::vector<Room> Unknown(const std::vector<Room>& rooms, const Ids& known) {
	std::vector<Room> unknown;
	for (const auto& room : rooms)
		if (!known.contains(room.id)) unknown.push_back(room);
	return unknown;
}

bool Enterable(const LevelRoute::Reach& reach, const Room& room, bool known) {
	using Answer = LevelRoute::Reach::Answer;
	const auto bounds = NativeRooms::Subtiles(room);
	if (known) return reach.Within(bounds) == Answer::Reached;
	return reach.Within(NativeRooms::Bounds{bounds.minX - EdgeWithin, bounds.minY, bounds.maxX + EdgeWithin, bounds.maxY}) == Answer::Reached
		|| reach.Within(NativeRooms::Bounds{bounds.minX, bounds.minY - EdgeWithin, bounds.maxX, bounds.maxY + EdgeWithin}) == Answer::Reached;
}

bool MayLeadOn(const LevelRoute::Reach& reach, const LevelRoute::Area& goal) {
	return reach.Within(goal) != LevelRoute::Reach::Answer::CutOff;
}

std::optional<uint64_t> Nearest(Position target, const std::vector<Room>& enterable) {
	std::optional<uint64_t> nearest;
	double best = 0;
	for (const auto& room : enterable) {
		const double away = Away(target, NativeRooms::Subtiles(room));
		if (nearest && away >= best) continue;
		nearest = room.id;
		best = away;
	}
	return nearest;
}
}
