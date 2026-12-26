#include "party_trail.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::PartyTrail {
namespace {
// Zero until the server has sent a place.
bool Received(Position at) { return at.x > 0 && at.y > 0; }
bool Same(Position a, Position b) { return a.x == b.x && a.y == b.y; }
// How far rounding may have put a point off the ground it stands for.
constexpr double RoundedOff = PointCells * 0.71; // half a step each way
}

void Ledger::Keep(int level, Position at) {
	auto& kept = levels_[level];
	const auto x = std::lround(at.x / PointCells), y = std::lround(at.y / PointCells);
	if (x < 0 || y < 0) return; // no such place, and no key
	const uint64_t key = static_cast<uint64_t>(x) << 32 | static_cast<uint64_t>(y);
	if (kept.seen.contains(key)) return;
	if (kept.points.size() >= MaxPoints) {
		if (!std::exchange(kept.full, true)) full_ = level;
		return;
	}
	kept.seen.insert(key);
	kept.points.push_back({static_cast<double>(x) * PointCells, static_cast<double>(y) * PointCells});
}

// Whether the roster's word on a member is about the level it names. The level and the place arrive
// apart, so after a change of level the place is the old level's until it changes too.
bool Ledger::Current(Member& member, const Sample& sample, uint64_t now) {
	const bool moved = member.listed && !Same(member.rosterAt, sample.at);
	if (member.listed && member.rosterLevel != sample.level) member.stale = true;
	if (moved) {
		member.stale = false;
		moved_.push_back({sample.member, sample.level, sample.at, now - member.rosterMs});
	}
	if (!member.listed || moved) member.rosterMs = now;
	member.listed = true;
	member.rosterLevel = sample.level;
	member.rosterAt = sample.at;
	return !member.stale;
}

void Ledger::Follow(Member& member, const Sample& sample, uint64_t since, uint64_t now) {
	if (member.level == sample.level && !Same(member.at, sample.at)) {
		const double dx = sample.at.x - member.at.x, dy = sample.at.y - member.at.y, apart = std::hypot(dx, dy);
		const double seconds = static_cast<double>(now - std::min(now, member.since)) / 1000;
		if (apart <= JoinWithin && apart <= RunPace * seconds)
			for (double along = PointCells; along < apart; along += PointCells)
				Keep(sample.level, {member.at.x + dx * along / apart, member.at.y + dy * along / apart});
	}
	Keep(sample.level, sample.at);
	member.level = sample.level;
	member.at = sample.at;
	member.since = since;
}

void Ledger::Observe(uint64_t session, uint32_t self, const std::vector<Sample>& samples, uint64_t now) {
	if (session != session_) {
		Clear();
		session_ = session;
	}
	std::set<uint32_t> party, live;
	for (const auto& sample : samples) {
		if (!sample.party || !sample.member || sample.member == self) continue;
		party.insert(sample.member);
		if (sample.live) live.insert(sample.member);
	}
	// One who left the party and joins it again starts afresh.
	std::erase_if(members_, [&](const auto& entry) { return !party.contains(entry.first); });
	for (const auto& sample : samples) {
		if (!party.contains(sample.member) || !sample.party || sample.level <= 0) continue;
		auto& member = members_[sample.member];
		if (sample.live) { Follow(member, sample, now, now); continue; }
		const bool current = Current(member, sample, now);
		// The unit itself is where they are; the roster may still have an older place.
		if (!current || !Received(sample.at) || live.contains(sample.member)) continue;
		// A place in the roster is as old as its first sight: they may have run on from it at once.
		Follow(member, sample, member.rosterMs, now);
	}
}

// The rooms not met before, taken in. A room of another size in a known one's place is another map: all begins anew.
std::vector<Room> Ledger::Meet(Level& level, const std::vector<Room>& rooms) {
	const auto differs = [&](const Room& room) {
		const auto known = level.index.find(room.id);
		return known != level.index.end() && (level.rooms[known->second].tileWidth != room.tileWidth || level.rooms[known->second].tileHeight != room.tileHeight);
	};
	if (std::any_of(rooms.begin(), rooms.end(), differs)) {
		level.rooms.clear();
		level.index.clear();
		level.inside.clear();
		level.touched.clear();
	}
	std::vector<Room> added;
	for (const auto& room : rooms) {
		if (!level.index.try_emplace(room.id, level.rooms.size()).second) continue;
		level.rooms.push_back(room);
		added.push_back(room);
	}
	return added;
}

bool Ledger::Inside(Position at, const std::vector<Room>& rooms) {
	compared_ += rooms.size();
	return std::any_of(rooms.begin(), rooms.end(), [&](const Room& room) { return KnownGround::Away(at, NativeRooms::Subtiles(room)) <= RoundedOff; });
}

void Ledger::Touch(Position at, const std::vector<Room>& rooms, KnownGround::Ids& touched) {
	compared_ += rooms.size();
	KnownGround::Touch(at, rooms, touched);
}

const KnownGround::Ids& Ledger::Touched(int level, const std::vector<Room>& rooms) {
	static const KnownGround::Ids None;
	const auto found = levels_.find(level);
	if (found == levels_.end()) return None;
	auto& kept = found->second;
	if (const auto added = Meet(kept, rooms); !added.empty()) {
		for (size_t point = 0; point < kept.inside.size(); ++point) {
			const auto at = kept.points[point];
			if (kept.inside[point]) Touch(at, added, kept.touched);
			else if (Inside(at, added)) {
				kept.inside[point] = true;
				Touch(at, kept.rooms, kept.touched);
			}
		}
	}
	// With no rooms met yet a point waits: it would be held against nothing.
	while (!kept.rooms.empty() && kept.inside.size() < kept.points.size()) {
		const auto at = kept.points[kept.inside.size()];
		kept.inside.push_back(Inside(at, kept.rooms));
		if (kept.inside.back()) Touch(at, kept.rooms, kept.touched);
	}
	return kept.touched;
}

size_t Ledger::Points(int level) const {
	const auto found = levels_.find(level);
	return found == levels_.end() ? 0 : found->second.points.size();
}

int Ledger::TakeFull() { return std::exchange(full_, 0); }
std::vector<Moved> Ledger::TakeMoved() { return std::exchange(moved_, {}); }

void Ledger::Forget(int level) {
	levels_.erase(level);
	// Where they stand now is no line back over what was forgotten.
	for (auto& [id, member] : members_)
		if (member.level == level) member.level = 0;
}
}
