#include "patience.h"
#include "test_support.h"
#include "update_count.h"

using namespace D2RAccess;

int main() {
	// The waits of the keyboard's menus (docs/time-limits.md, 4), at 144, 60 and 7 updates a second and at the slowest seen.
	struct Wait { int updates; uint64_t ms; };
	for (const uint64_t each : {7u, 16u, 143u, 266u})
		for (const auto [updates, ms] : {Wait{2, 30}, Wait{2, 120}, Wait{3, 100}, Wait{3, 150}, Wait{3, 250}, Wait{5, 400}}) {
			Patience patience(updates, ms);
			for (const uint64_t begun : {1000u, 90000u}) { // the second time as the first
				patience.Begin(begun);
				const auto since = UpdateCount::At(begun);
				uint64_t now = begun;
				int seen = 0;
				bool over = false;
				while (!over) {
					now += each;
					++seen;
					UpdateCount::Next();
					over = patience.Over(now);
					Check(over == (seen >= updates && now - begun >= ms), "a wait has had its updates and its time, and is over as soon as it has");
					Check(over == UpdateCount::Passed(since, now, ms, static_cast<uint64_t>(updates)), "counted for it or by itself");
				}
				Check(now - begun < ms + each || seen == updates, "no longer than the two ask");
			}
		}
	Passed();
}
