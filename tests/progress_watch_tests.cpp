#include "progress_watch.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace Progress;
using Answer = Spending::Answer;

namespace {
void LevelsGained() {
	Levels levels;
	Check(!levels.Update(1, 1, false, 1000) && !levels.Update(1, 12, false, 1500) && !levels.Update(1, 12, false, 60000) && !levels.Update(1, 13, true, 60200)
		&& !levels.Update(1, 13, true, 70000), "the level a game is joined with is no news, however long its stats take");
	Check(!levels.Update(1, 14, true, 70200), "a level gained waits for its points");
	Check(levels.Update(1, 14, true, 70200 + PointsMs) && !levels.Update(1, 14, true, 71000), "and is news once");
	Check(!levels.Update(1, 15, true, 72000) && !levels.Update(1, 17, true, 72200) && !levels.Update(1, 17, true, 72400) && levels.Update(1, 17, true, 72500),
		"several at once are one");
	Check(!levels.Update(2, 40, true, 80000) && !levels.Update(2, 40, true, 90000), "another character's level is no news");
	Check(!levels.Update(2, 39, true, 91000) && !levels.Update(2, 39, true, 92000), "nor is a lower one");
	Check(!levels.Update(3, 5, true, 100000) && !levels.Update(3, 6, true, 100016) && levels.Update(3, 6, true, 100016 + PointsMs), "one gained right after joining is");
}

void PointSpent() {
	Spending spending;
	Check(spending.Update(1, 0, 0) == Answer::None && !spending.Skill(), "nothing is watched before a click");
	spending.Clicked(39, 1, 1000);
	Check(spending.Update(1, 0, 1030) == Answer::None, "the click waits for the game");
	spending.Sent(39, 1, 1148);
	Check(spending.Update(1, 0, 1700) == Answer::None, "an order sent waits for the server");
	Check(spending.Update(0, 0, 1750) == Answer::None, "the point is gone, the icon still shows the old level");
	Check(spending.Update(0, 1, 1780) == Answer::Spent && spending.Skill() == 39, "the new level shows");
	spending.Clear();
	Check(spending.Update(0, 1, 9000) == Answer::None, "and is told once");
	spending.Clicked(99, 2, 1000);
	spending.Sent(99, 2, 1032);
	Check(spending.Update(2, 2, 1016) == Answer::None, "an update that began before the order went out refuses nothing");
}

void LevelUnread() {
	Spending spending;
	spending.Sent(39, 3, 1000);
	Check(spending.Update(2, 0, 1100) == Answer::None && spending.Update(2, 0, 1100 + ShownMs) == Answer::Spent, "a tree shut meanwhile shows no level");
}

void NotSpent() {
	Spending spending;
	spending.Clicked(65, 1, 1000);
	Check(spending.Update(1, 0, 1000 + UnsentMs - 1) == Answer::None && spending.Update(1, 0, 1000 + UnsentMs) == Answer::Refused,
		"the game did nothing with the click");
	spending.Clear();
	spending.Sent(65, 1, 5000);
	Check(spending.Update(1, 0, 5000 + AnswerMs - 1) == Answer::None && spending.Update(1, 0, 5000 + AnswerMs) == Answer::Refused, "or the server with the order");
}

void KeyHeld() {
	Spending spending;
	spending.Clicked(99, 1, 1000);
	for (uint64_t now = 1000; now <= 2500; now += 100) {
		spending.Held(now);
		Check(spending.Update(1, 0, now) == Answer::None, "a click whose key is still down has not been refused");
	}
	Check(spending.Update(1, 0, 2500 + UnsentMs - 1) == Answer::None && spending.Update(1, 0, 2500 + UnsentMs) == Answer::Refused, "it is after the key came up");
	spending.Clear();
	spending.Sent(99, 1, 5000);
	spending.Held(6000);
	Check(spending.Update(1, 0, 5000 + AnswerMs) == Answer::Refused, "and an order sent waits for the server, not for the key");
}

void TwoPoints() {
	Spending spending;
	spending.Sent(39, 5, 1000);
	(void)spending.Update(5, 1, 1010);
	spending.Sent(39, 5, 1200);
	Check(spending.Update(4, 2, 1210) == Answer::None && spending.Update(3, 3, 1350) == Answer::Spent, "two quick points are told together");
	spending.Clear();
	spending.Sent(39, 1, 2000);
	(void)spending.Update(1, 1, 2010);
	spending.Sent(39, 1, 2200);
	Check(spending.Update(0, 2, 2300) == Answer::None && spending.Update(0, 2, 2200 + AnswerMs) == Answer::Spent, "of which the second may be one too many");
	spending.Clear();
	spending.Clicked(39, 2, 5000);
	spending.Clicked(40, 2, 5100);
	Check(spending.Skill() == 40, "another skill takes the place of the first");
}

void ChoicesOnOpening() {
	TreeChoices choices;
	Check(!choices.Due(true, 1000), "the tab the tree opened on comes first");
	Check(choices.Waits(1000) && !choices.Waits(1000 + UnnamedMs), "the choices are owed until the tab has had its time");
	choices.Named();
	Check(choices.Due(true, 1030) && !choices.Due(true, 1060), "then the choices, once");
	Check(!choices.Waits(1060), "said, nothing is owed");
	choices.Closed();
	Check(!choices.Due(true, 5000) && choices.Due(true, 5000 + UnnamedMs), "a tree nothing reads says them all the same");
	choices.Closed();
	(void)choices.Due(true, 9000);
	choices.Named();
	choices.Said();
	Check(!choices.Due(true, 9030), "a branch that brought them is not followed by them");
	choices.Closed();
	choices.Named();
	Check(!choices.Due(false, 12000), "none left is another reader's to say");
	Check(choices.Follows(12000), "which waits for the tab as well");
	choices.Closed();
	Check(!choices.Follows(13000), "a tree not looked at yet has said nothing");
	(void)choices.Due(false, 13000);
	Check(!choices.Follows(13030) && choices.Follows(13000 + UnnamedMs), "nor one whose tab is still to be said, for a while");
}

void Numbers() {
	Check(LevelShown("1") == 1 && LevelShown("20") == 20 && !LevelShown("F1") && !LevelShown("") && !LevelShown("1234"), "a level is digits alone");
	Check(PointsShown("1 Skill Choice Remaining") == 1 && PointsShown("Puntos: 12") == 12 && PointsShown("0 left") == 0 && PointsShown("none") == -1,
		"the number of a line of points");
}
}

int main() {
	LevelsGained();
	PointSpent();
	LevelUnread();
	NotSpent();
	KeyHeld();
	TwoPoints();
	ChoicesOnOpening();
	Numbers();
	Passed();
}
