#include "click_watch.h"

#include <utility>

namespace D2RAccess::ClickWatch {
void Watch::Press(uint64_t ms) {
	*this = {};
	down_ = active_ = true;
	pressed_ = last_ = ms;
}

Event Watch::Tick(const Sight& sight) {
	if (!active_) return Event::Nothing;
	const uint64_t passed = sight.ms - std::exchange(last_, sight.ms);
	const auto over = [&](Event event) { active_ = false; return event; };
	if (sight.sent) return over(Event::Sent);
	switch (sight.pending) {
	case Pending::Other: return over(Event::TookOver);
	case Pending::None:
		idle_ += passed;
		return idle_ >= DropMs ? over(Event::Dropped) : Event::Nothing;
	case Pending::Ours: break;
	}
	walked_ = true;
	idle_ = 0;
	stood_ = sight.still ? stood_ + passed : 0;
	return stood_ >= StuckMs || Since(sight.ms) >= LongestMs ? over(Event::Stuck) : Event::Nothing;
}
}
