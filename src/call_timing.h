#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// How long the calls of one kind take: a summary of every `Batch` of them, and which single ones were slow. Pure.
// docs/speech-priority.md#what-the-log-says
namespace D2RAccess::CallTiming {
// Policy. A wait shorter than this is not noticed as one.
inline constexpr uint64_t SlowUs = 100'000;
inline constexpr size_t Batch = 25; // odd, so that one call is the median

constexpr bool Slow(uint64_t us) { return us >= SlowUs; }

struct Summary { size_t count = 0; uint64_t medianUs = 0, maximumUs = 0; };

class Times {
public:
	Times() { taken_.reserve(Batch); }
	// The summary, once a batch is full.
	std::optional<Summary> Add(uint64_t us) {
		taken_.push_back(us);
		if (taken_.size() < Batch) return std::nullopt;
		std::ranges::sort(taken_);
		const Summary summary{taken_.size(), taken_[taken_.size() / 2], taken_.back()};
		taken_.clear();
		return summary;
	}
private:
	std::vector<uint64_t> taken_;
};
}
