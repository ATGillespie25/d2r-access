#include "failure_notice.h"
#include "test_support.h"

using namespace D2RAccess::FailureNotice;

int main() {
	{
		// The panel is opened anew every 16 ms (2026-12-30, 19:15:29), and its words are read before it goes down again.
		Watch watch;
		watch.Asked();
		Check(!watch.Open() && watch.Found("anything").empty() && !watch.Owes(9000, true), "nothing before it opens");
		watch.Opened(1000);
		Check(watch.Looks() && watch.Found("").empty() && !watch.Owes(1010, false), "an empty one is looked at again");
		Check(watch.Waits(1010) && !watch.Waits(1000 + WordsMs), "a panel with no words yet is owed them for a while");
		watch.Opened(1016);
		Check(watch.Found("Failed to join game") == "Failed to join game", "its words are said");
		for (uint64_t now = 1032; now < 3500; now += 16) {
			watch.Opened(now);
			Check(watch.Found("Failed to join game").empty() && !watch.Owes(now, false), "once, however often it opens");
		}
		Check(!watch.Owes(3500, true), "and not as it goes");
		Check(!watch.Waits(1032), "nothing more is owed once it was told");
		watch.Shut();
		watch.Opened(9000);
		Check(watch.Found("Failed to join game") == "Failed to join game", "the next failure is said again");
	}
	{
		// It never shows any words that can be read.
		Watch watch;
		watch.Asked();
		for (uint64_t now = 1000; now < 1000 + WordsMs; now += 16) {
			watch.Opened(now);
			Check(!watch.Owes(now, false), "its words are waited for");
		}
		Check(watch.Owes(1000 + WordsMs, false) && Key(watch.Joined()) == "strgamefailjoin", "then the game's own line stands in");
		watch.Said("failed to join game");
		Check(!watch.Owes(1000 + WordsMs, false) && !watch.Owes(5000, true), "once");
		Check(watch.Found("Bad password") == "Bad password", "and words that come after all are said");
		watch.Shut();
		watch.Opened(8000);
		Check(watch.Owes(8016, true), "gone before that, it is told as it goes");
	}
	{
		Watch watch;
		watch.Asked();
		watch.Played();
		Check(Key(watch.Joined()) == "strgamefailunknown", "a game that was played was not failed to be joined");
		watch.Asked();
		Check(Key(watch.Joined()) == "strgamefailjoin", "and the next one is another");
	}
	Passed();
}
