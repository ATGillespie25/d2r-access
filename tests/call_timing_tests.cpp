#include "call_timing.h"
#include "test_support.h"

using namespace D2RAccess::CallTiming;

int main() {
	Times times;
	for (size_t call = 1; call < Batch; ++call) Check(!times.Add(call * 1000), "no summary before the batch is full");
	const auto full = times.Add(900'000);
	Check(full && full->count == Batch && full->medianUs == 13'000 && full->maximumUs == 900'000, "count, median and maximum, whatever one slow call does");
	for (size_t call = 1; call < Batch; ++call) Check(!times.Add(2000), "a batch is told of once");
	const auto next = times.Add(2000);
	Check(next && next->medianUs == 2000 && next->maximumUs == 2000, "and the next begins anew");
	Check(!Slow(SlowUs - 1) && Slow(SlowUs), "slow begins at the limit");
	Spread spread;
	for (size_t call = 1; call < Batch * 4; ++call) Check(!spread.Add(1000), "nothing to say of the first calls yet");
	const auto first = spread.Add(5000);
	Check(first && first->count == Batch * 4 && first->medianUs == 1000 && first->maximumUs == 5000, "then the median and maximum of all of them");
	Check(!spread.Add(5900) && !spread.Add(1000), "a maximum hardly above the last one said is no news");
	const auto worse = spread.Add(7000);
	Check(worse && worse->maximumUs == 7000, "a millisecond above it is");
	size_t said = 0;
	for (size_t call = 0; call < 3000; ++call) said += spread.Add(1000).has_value();
	Check(said == 4, "after that only as the calls double");
	Passed();
}
