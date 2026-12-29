#include "panel_audit.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using D2RAccess::PanelAudit::Watch;
using Names = std::vector<std::string>;

namespace {
void Check(bool ok, const char* what) {
	if (ok) return;
	std::printf("FAILED: %s\n", what);
	std::exit(1);
}
}

int main() {
	Watch watch;
	Check(!watch.Note({"A", "B"}, {"B", "A"}) && !watch.Note({"A", "B"}, {"B", "A", "A"}), "order and repeats are no difference");

	Check(!watch.Note({"A", "B"}, {"A"}), "a new difference waits for the next update");
	Check(!watch.Note({"A"}, {"A"}) && watch.Settled() == 1, "gone by then: counted, not reported");

	Check(!watch.Note({"A", "B"}, {"A", "C"}), "waits");
	const auto held = watch.Note({"A", "B"}, {"A", "C"});
	Check(held && held->onlyMessages == Names{"B"} && held->onlyGame == Names{"C"}, "still there on the next update: reported");
	Check(!watch.Note({"A", "B"}, {"A", "C"}) && !watch.Note({"A", "B", "D"}, {"A", "C", "D"}), "once, however the lists change around it");

	Check(!watch.Note({"A"}, {"A", "C"}) && !watch.Note({"A"}, {"A"}) && watch.Settled() == 2, "a difference that changed before it held is counted");
	const auto agreed = watch.Note({"A"}, {"A"});
	Check(agreed && agreed->onlyMessages.empty() && agreed->onlyGame.empty(), "the lists agreeing again is reported");
	Check(!watch.Note({"A"}, {"A"}), "once");

	Watch blip;
	Check(!blip.Note({}, {"X"}) && !blip.Note({}, {"Y"}) && !blip.Note({}, {}) && !blip.Note({}, {}) && blip.Settled() == 2,
		"differences that each last one update are never reported");
	std::puts("panel audit: ok");
	return 0;
}
