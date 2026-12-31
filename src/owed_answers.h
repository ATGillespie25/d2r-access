#pragma once

#include <span>

// What the mod is still waiting for in silence, asked of the service that waits. For test mode's `settle`, which else
// could only wait out the longest of these waits (test_driver.cpp). UI thread.
//
// A row is a wait after which the mod may say or do something with no further input. Each is over by itself: a service
// that is no longer ticked must not hold a settle for good. No row for a wait shorter than a settle's quiet, for news
// that waits for calm, or for what speaks up unasked after a while (a screen's hint, the tutorial's lessons).
namespace D2RAccess::OwedAnswers {
struct Row {
	const char* name; // as `status` tells it: one word
	bool (*owed)();
};
std::span<const Row> Rows();
// The name of the first row that is owed something, or null.
const char* First();
// The last row: news that only waits for a silence, which a settle may give it by hearing a pretended line out.
inline constexpr const char* News = "news";
}
