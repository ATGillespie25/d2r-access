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
	Passed();
}
