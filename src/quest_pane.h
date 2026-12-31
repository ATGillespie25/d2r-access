#pragma once

#include <utility>

// Whose words the quest log's pane holds. The keyboard's cursor clicks the quest it comes to, and until the game has
// changed the pane it is the last quest's, or blank: read then, a quest with an objective was "Empty" (2026-12-30).
// UI thread. docs/quests.md
namespace D2RAccess::QuestPane {
class State {
public:
	constexpr void Clicked() { owes_ = clicked_ = true; }
	// The game's QuestLogPanelMessage SelectQuest. It comes as the log opens as well, and after a click on the quest that
	// is open already (MEASURED 2026-12-30).
	constexpr void Selected() { owes_ = false; }
	// Every update, after the readers. `clicking`: the game has yet to have the whole click. A quest the player hasn't
	// been given sends no such message (SEEN 2026-12-29 and 30), and any other sends it as it handles the button coming up
	// (MEASURED 2026-12-30), so the end of the click ends the wait.
	constexpr void Update(bool clicking) { if (!clicking) owes_ = false; }
	constexpr bool Owes() const { return owes_; }
	// The game has had the cursor's click, so the pane is the quest's. A pad's quests are come to without one.
	constexpr bool Answered() const { return clicked_ && !owes_; }
	constexpr void Reset() { owes_ = clicked_ = false; }
private:
	bool owes_ = false, clicked_ = false;
};
inline State& Shared() { static State state; return state; }
}
