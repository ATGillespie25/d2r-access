#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace D2RAccess::MultiplayerStatus {

struct Snapshot {
	std::string hostingLabel;
	std::string hostingValue;
	std::string browseEmpty;
	std::string selectedName; // of the game chosen: another one with the same details is news all the same
	std::vector<std::string> selectedDetails;
	bool onGame = true; // the player is on the games: only there do the chosen one's details need no word of whose they are
};

class Reader {
public:
	std::vector<std::string> Update(const Snapshot& snapshot, uint64_t now);
	void Reset();
private:
	Snapshot candidate_, spoken_;
	uint64_t candidateSince_ = 0;
	bool pending_ = false;
};

}
