#pragma once

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

// What a test waits for while it holds a key, when nothing settles: a walk of some length, or a silence. Pure.
// Unit-tested (tests/held_key_watch_tests.cpp). docs/background/driving.md#keys-that-are-held
namespace D2RAccess::HeldKeyWatch {
struct Place { int x = 0, y = 0; bool operator==(const Place&) const = default; };

class Walk {
public:
	// A character that hasn't left its subtile for so many updates stands: more than any pause of a held walk. Policy.
	static constexpr unsigned StandingUpdates = 90;
	explicit Walk(int wanted) : wanted_(wanted) {}
	// Once an update, with nothing while the place can't be read. The answer, once it is over.
	std::optional<std::string> Next(const std::optional<Place>& at) {
		if (at && !from_) from_ = at;
		still_ = at && at == last_ ? still_ + 1 : 0;
		if (at) last_ = at;
		else if (++unread_ > StandingUpdates) return "error: where the character is can't be read";
		if (!from_ || !at) return std::nullopt;
		const int gone = static_cast<int>(std::lround(std::hypot(at->x - from_->x, at->y - from_->y)));
		const std::string where = " from " + std::to_string(from_->x) + "," + std::to_string(from_->y) + " to " + std::to_string(at->x) + "," + std::to_string(at->y);
		if (gone >= wanted_) return "walked " + std::to_string(gone) + where;
		if (still_ >= StandingUpdates) return "stands after " + std::to_string(gone) + where;
		return std::nullopt;
	}
private:
	int wanted_;
	std::optional<Place> from_, last_;
	unsigned still_ = 0, unread_ = 0;
};

class Quiet {
public:
	// `ms`: how long nothing may be said. `spoken` changes with each line, `busy` while one is still being said.
	explicit Quiet(uint64_t ms) : ms_(ms) {}
	bool Next(uint64_t now, unsigned long long spoken, bool busy) {
		if (!since_ || spoken != spoken_ || busy) since_ = now;
		spoken_ = spoken;
		return now - since_ >= ms_;
	}
private:
	uint64_t ms_, since_ = 0;
	unsigned long long spoken_ = 0;
};
}
