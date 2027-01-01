#include "away_course.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace D2RAccess::BackAway {
namespace {
double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
double Dot(Position a, Position b) { return a.x * b.x + a.y * b.y; }
}

void Watch::Look(Position player, const std::vector<Foe>& seen, const std::vector<uint32_t>& alive, uint64_t now) {
	for (const auto& foe : seen) {
		const auto known = std::find_if(known_.begin(), known_.end(), [&](const Known& other) { return other.foe.id == foe.id; });
		if (known == known_.end()) known_.push_back({foe, now});
		else { known->foe = foe; known->seenMs = now; }
	}
	std::erase_if(known_, [&](const Known& known) {
		return now - known.seenMs > RememberMs || (known.seenMs != now && std::find(alive.begin(), alive.end(), known.foe.id) == alive.end()); });
	for (auto& known : known_) known.near = Distance(player, known.foe.at) <= (known.near ? StillNear : Near);
	const bool any = std::any_of(known_.begin(), known_.end(), [](const Known& known) { return known.near; });
	foes_.clear();
	beyond_.clear();
	for (const auto& known : known_) (!any || known.near ? foes_ : beyond_).push_back(known.foe);
}

Course::Step Course::Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now,
	const Settings& settings) {
	const Position player = ground.world.player;
	way_ = Choose(ground, foes, beyond, Last(), settings);
	const bool first = !std::exchange(looked_, true);
	Step step{Last()};
	if (!way_) {
		turned_ = false;
		if (!corneredMs_) corneredMs_ = now;
		if (!saidCornered_ && (first || now - corneredMs_ >= CorneredMs)) {
			saidCornered_ = true;
			corneredAt_ = player;
			said_ = {}; // the next way is said, whichever it is
			step.say = Say::Cornered;
		}
		return step;
	}
	corneredMs_ = 0;
	if (saidCornered_ && Distance(player, corneredAt_) >= CorneredAgain) saidCornered_ = false;
	const bool none = said_.x == 0 && said_.y == 0;
	const bool turned = none || Dot(said_, way_->heading) < std::cos(Turned);
	// Two looks in a row, so that a step round something is not told as a turn.
	if (turned && (none || (turned_ && now - saidMs_ >= SayAgainMs))) {
		// The heading itself may lie near the edge of what its word covers.
		const double eighth = std::numbers::pi / 4, turn = std::round(std::atan2(way_->heading.y, way_->heading.x) / eighth) * eighth;
		said_ = {std::cos(turn), std::sin(turn)};
		saidMs_ = now;
		turned_ = false;
		step.say = Say::Direction;
	} else turned_ = turned;
	return step;
}
}
