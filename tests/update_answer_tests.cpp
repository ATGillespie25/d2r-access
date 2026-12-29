#include "update_answer.h"
#include "test_support.h"

using D2RAccess::UpdateAnswer;

int main() {
	UpdateAnswer playing;
	bool truth = true;
	int asked = 0;
	const auto ask = [&] { ++asked; return truth; };
	Check(playing.Get(ask) && playing.Get(ask) && asked == 2, "outside an update it is asked each time");
	playing.Begin();
	Check(playing.Get(ask) && asked == 3, "the first reader of an update asks");
	truth = false;
	Check(playing.Get(ask) && asked == 3, "and the others of that update are given its answer");
	playing.AskAgain();
	Check(!playing.Get(ask) && !playing.Get(ask) && asked == 4, "after something that may have changed it, it is asked once more");
	truth = true;
	playing.End();
	Check(playing.Get(ask) && asked == 5, "nothing is kept past the end of an update");
	truth = false;
	playing.Begin();
	Check(!playing.Get(ask), "nor carried into the next");
	Passed();
}
