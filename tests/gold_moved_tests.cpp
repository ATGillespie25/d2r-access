#include "gold_moved.h"
#include "quest_pane.h"
#include "test_support.h"

using namespace D2RAccess;

int main() {
	// 23:27:55.956 the box confirmed, .961 "7 gold", 56.754 "5 gold" (2026-12-30).
	GoldMoved::Wait wait;
	Check(!wait.Owes(), "nothing is waited for before the box is confirmed");
	wait.Confirmed(7, true, 1000);
	Check(wait.Owes() && !wait.Update(7, 1005) && wait.Owes(), "the old amount is not the answer");
	Check(wait.Update(5, 1798) == -2 && !wait.Owes(), "the new one is, and by how much");
	wait.Confirmed(5, true, 2000);
	Check(wait.Update(9, 2300) == 4 && !wait.Owes(), "taken out of the stash it is more");
	wait.Confirmed(5, false, 3000);
	Check(!wait.Owes(), "an amount of nothing moves nothing");
	wait.Confirmed(-1, true, 3000);
	Check(!wait.Owes(), "nor is what cannot be read waited for");
	wait.Confirmed(5, true, 4000);
	Check(!wait.Update(-1, 4100) && wait.Owes(), "a look without an amount says nothing of it");
	Check(!wait.Update(5, 4000 + GoldMoved::Wait::AnswerMs) && !wait.Owes(), "a refusal has no sign but that nothing changes");

	QuestPane::State pane;
	Check(!pane.Owes(), "a pad's quest log has no click to wait for");
	pane.Selected(); // as the log opens
	pane.Clicked();
	Check(pane.Owes(), "a quest clicked is not read from the pane of the one before");
	pane.Selected();
	Check(!pane.Owes(), "until the game has selected it");
	pane.Clicked();
	for (int i = 0; i < 20; ++i) pane.Update(true);
	Check(pane.Owes(), "however long the click takes");
	pane.Update(false); pane.Update(false);
	Check(pane.Owes(), "and the game to take it from Windows");
	pane.Update(false);
	Check(!pane.Owes(), "but one not given yet selects nothing, and is read then: \"Empty\"");
	pane.Clicked();
	pane.Update(false);
	Check(pane.Owes(), "the next click is counted anew");
	Passed();
}
