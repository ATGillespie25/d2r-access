#pragma once

#include <cstdint>
#include <string>

// The title of a tab or a branch that was just said, and what queues behind it. Pure state.
namespace D2RAccess::TabTitle {
class Tracker {
public:
	// A tab changed, and `title` is being said for it.
	void Said(std::string title, uint64_t now);
	// Whether the readout of `focusKey` queues behind the title instead of cutting it off. One
	// that does loses the title it begins with; the first that does not ends the wait.
	bool Behind(std::string& text, const std::string& focusKey, uint64_t now);
	void Reset();

private:
	// When a tab last changed. The first readout after it queues behind the title
	// the window announcer is still speaking instead of cutting it off -- the skill
	// tree's first skill arrived about 350 ms into "Skill Tree" and interrupted it
	// (MEASURED 2026-09-21 13:03:30). Later readouts interrupt as usual.
	uint64_t changedAt_ = 0;
	// The focus first read behind the title. What follows on that same focus while the
	// title may still be speaking queues too: a skill's description renders ~350 ms after
	// its name and cut the branch off when it interrupted (a tester, 2026-10-12).
	std::string focus_;
	// The title that tab change spoke, so the readout queued behind it does not
	// begin by saying it again ("Inventory", then "Inventory. Belt...").
	std::string title_;
};
}
