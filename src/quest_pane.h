#pragma once

#include <utility>

// Whose words the quest log's pane holds. The keyboard's cursor clicks the quest it comes to, and until the game has
// changed the pane it is the last quest's, or blank: read then, a quest with an objective was "Empty" (2026-12-30).
// UI thread. docs/quests.md
namespace D2RAccess::QuestPane {
class State {
public:
	// A quest the player hasn't been given sends no such message (SEEN 2026-12-29 and 30), so the wait ends once the game
	// has had the whole click. It answers in the update the button comes up in when the click is its own event (MEASURED
	// 2026-12-30), and one that goes through Windows is with it by the next. INFERRED: a third to spare.
	static constexpr int Updates = 3;
	constexpr void Clicked() { owes_ = true; after_ = 0; }
	// The game's QuestLogPanelMessage SelectQuest. It comes as the log opens as well, and after a click on the quest that
	// is open already (MEASURED 2026-12-30).
	constexpr void Selected() { owes_ = false; }
	// Every update, after the readers. `clicking`: the click is not through yet.
	constexpr void Update(bool clicking) { if (owes_ && !clicking && ++after_ >= Updates) owes_ = false; }
	constexpr bool Owes() const { return owes_; }
	constexpr void Reset() { owes_ = false; }
private:
	bool owes_ = false;
	int after_ = 0;
};
inline State& Shared() { static State state; return state; }
}
