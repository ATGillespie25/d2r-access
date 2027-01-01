#include "seen_press.h"
#include "test_support.h"

using D2RAccess::SeenPress;

namespace {
// How often one press clicks when looks come `each` ms apart and the loader delivers it `delivery` ms after the key went
// down, which was `into` ms after a look; a negative delivery is none at all.
int Clicks(uint64_t each, uint64_t into, int delivery) {
	const uint64_t pressed = 1000 + into, delivered = delivery < 0 ? 0 : pressed + static_cast<uint64_t>(delivery);
	int clicks = delivery < 0 ? 0 : 1;
	SeenPress seen;
	bool waiting = false, down = false;
	for (uint64_t now = 1000; now < 3000; now += each) {
		if (now >= pressed && !down) {
			down = waiting = true;
			seen.Begin(now, now - each);
		}
		if (!waiting) continue;
		if (seen.Delivered(delivered && delivered <= now ? delivered : 0)) waiting = false;
		else if (seen.Over(now)) { waiting = false; ++clicks; }
	}
	return clicks;
}
}

int main() {
	for (const uint64_t each : {7u, 16u, 143u, 266u}) // 144, 60 and 7 updates a second, and the slowest seen
		for (uint64_t into = 1; into < each; into += 3) {
			Check(Clicks(each, into, -1) == 1, "a press the loader keeps to itself counts once");
			Check(Clicks(each, into, 0) == 1, "one it delivered before the look that sees the key down counts once");
			Check(Clicks(each, into, 50) == 1, "and one it delivers a little later");
		}
	for (const uint64_t each : {143u, 266u}) Check(Clicks(each, 1, static_cast<int>(each) + 20) == 1, "also in the update after, when that is long");
	SeenPress seen;
	seen.Begin(5000, 5000);
	Check(!seen.Delivered(4000) && !seen.Delivered(0) && seen.Delivered(4900), "a delivery of long ago was another press");
	Passed();
}
