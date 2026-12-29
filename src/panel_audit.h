#pragma once

#include <optional>
#include <string>
#include <vector>

// Holds the open panels kept from messages (panel_state.h) against the game's own list, to decide from a live log
// whether the game's list can take its place. Pure.
namespace D2RAccess::PanelAudit {
// A difference that held for two updates, or the lists agreeing again after one: both empty.
struct Report {
	std::vector<std::string> onlyMessages, onlyGame; // sorted
};

class Watch {
public:
	// Once per update, with the names of both lists in any order. A difference is reported when it is still there
	// on the next update, and once; one that has gone or changed by then is only counted.
	std::optional<Report> Note(const std::vector<std::string>& messages, const std::vector<std::string>& game);
	// Differences that did not last to the next update.
	unsigned Settled() const { return settled_; }

private:
	Report reported_;
	std::optional<Report> pending_;
	unsigned settled_ = 0;
};
}
