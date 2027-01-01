#pragma once

#include <cstdint>

// When Act II's darkness falls, told from the client's own flag. docs/quests.md
namespace D2RAccess::EclipseWatch {
// The server repeats the flag as a game is joined and as an act loads, which is no fall. So a rise counts only once the act
// was seen light in play with the quest not begun, and only the first time in a game: nothing but the altar lifts the darkness, and it does not fall again.
class Watch {
public:
	enum class Change : uint8_t { None, Fell, Repeated };
	// `act` is the act the client holds. `begun` is the quest's word as it was on joining: the client is not told when the quest starts.
	Change Update(uint64_t session, uintptr_t act, bool dark, bool loading, bool begun) {
		if (session != session_) { *this = {}; session_ = session; }
		if (act != act_) { act_ = act; light_ = false; }
		const bool rose = dark && !dark_, fell = rose && light_ && !fallen_;
		dark_ = dark;
		if (dark) fallen_ = true;
		else if (!loading && !begun) light_ = true;
		return fell ? Change::Fell : rose ? Change::Repeated : Change::None;
	}

private:
	uint64_t session_ = 0;
	uintptr_t act_ = 0;
	bool light_ = false, fallen_ = false, dark_ = false;
};
}
