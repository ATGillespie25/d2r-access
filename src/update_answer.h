#pragma once

#include <optional>

namespace D2RAccess {
// A yes or no that costs something to find out, found out once in an update and kept to its end.
// Outside an update it is found out each time: nothing would say when it is stale.
class UpdateAnswer {
public:
	void Begin() { within_ = true; known_.reset(); }
	void End() { within_ = false; known_.reset(); }
	// What this update has just done may have changed it.
	void AskAgain() { known_.reset(); }
	template<class Ask>
	bool Get(Ask&& ask) {
		if (known_) return *known_;
		const bool answer = ask();
		if (within_) known_ = answer;
		return answer;
	}
private:
	bool within_ = false;
	std::optional<bool> known_;
};
}
