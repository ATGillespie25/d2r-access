#include "away_course.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace D2RAccess::BackAway {
namespace {
double Distance(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }
double Dot(Position a, Position b) { return a.x * b.x + a.y * b.y; }
const Foe* Among(const std::vector<Foe>& foes, uint32_t id) {
	const auto found = std::ranges::find(foes, id, &Foe::id);
	return found == foes.end() ? nullptr : &*found;
}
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

Course::Step Course::Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now, bool moving,
	const Settings& settings) {
	const Position player = ground.world.player;
	const bool first = !last_;
	last_ = Find(ground, foes, beyond, Last(), settings);
	const auto& found = *last_;
	Step step{found.way ? &*found.way : nullptr, Say::Nothing, found.through, found.around};
	if (!found.way) {
		turned_ = false;
		++shutLooks_;
		const bool cut = found.out == Out::Cut;
		const auto* through = cut ? Among(foes, found.through) : nullptr;
		const size_t name = through ? through->name : 0;
		// In a pack one steps in front of another, and "Fallen" again tells nothing. With the one named dead it does: still shut in.
		if (cut && found.through != saidThrough_ && name && name == saidName_ && (Among(foes, saidThrough_) || Among(beyond, saidThrough_))) {
			saidThrough_ = found.through;
			step.instead = true;
		}
		const bool news = cut ? found.through != saidThrough_ : !saidShut_;
		// A gap that opens and shuts is not announced: past the first look of a press, it is said once a further
		// look finds no way either and the character has come to a halt. One being struck is never seen standing.
		if (news && (first || (shutLooks_ > 1 && !moving))) {
			if (cut) saidThrough_ = found.through, saidName_ = name;
			else saidShut_ = true;
			corneredAt_ = player;
			said_ = {}; // the next way is said, whichever it is
			step.say = cut ? Say::Cut : Say::Shut;
		}
		return step;
	}
	shutLooks_ = 0;
	if ((saidShut_ || saidThrough_) && Distance(player, corneredAt_) >= CorneredAgain) { saidShut_ = false; saidThrough_ = 0; saidName_ = 0; }
	// The heading itself may lie near the edge of what its word covers.
	const double eighth = std::numbers::pi / 4, turn = std::round(std::atan2(found.way->heading.y, found.way->heading.x) / eighth) * eighth;
	const Position word{std::cos(turn), std::sin(turn)};
	const bool none = said_.x == 0 && said_.y == 0;
	const bool turned = none || Dot(said_, found.way->heading) < std::cos(Turned);
	if (found.out == Out::Gap) {
		// Nothing is said through a gap: S does the running. One that goes on the same way beyond says nothing either.
		if (turned) said_ = word;
		turned_ = false;
		return step;
	}
	// Two looks in a row, so that a step round something is not told as a turn.
	if (turned && (none || (turned_ && now - saidMs_ >= SayAgainMs))) {
		said_ = word;
		saidMs_ = now;
		turned_ = false;
		step.say = Say::Direction;
	} else turned_ = turned;
	return step;
}
}
