#pragma once

#include <algorithm>
#include <array>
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

// For calls counted all session rather than by the batch: the median and maximum of all of them, at Batch * 4
// calls, at each doubling of that, and when a call is a new maximum by a millisecond once the first is said.
class Spread {
public:
	std::optional<Summary> Add(uint64_t us) {
		++buckets_[std::min<uint64_t>(us / BucketUs, Buckets - 1)];
		++count_;
		maximum_ = std::max(maximum_, us);
		const bool doubled = count_ >= next_;
		if (!doubled && (!said_ || maximum_ < said_ + NewMaximumUs)) return std::nullopt;
		if (doubled) next_ *= 2;
		said_ = maximum_;
		size_t below = 0, bucket = 0;
		while (bucket < Buckets - 1 && (below += buckets_[bucket]) * 2 < count_) ++bucket;
		return Summary{count_, bucket * BucketUs, maximum_};
	}
private:
	static constexpr uint64_t BucketUs = 100, NewMaximumUs = 1000;
	static constexpr size_t Buckets = 1000; // up to 100 ms; a longer call counts in the last
	std::array<size_t, Buckets> buckets_{};
	size_t count_ = 0, next_ = Batch * 4;
	uint64_t maximum_ = 0, said_ = 0;
};
}
