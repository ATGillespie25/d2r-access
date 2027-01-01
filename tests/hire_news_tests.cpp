#include "hire_news.h"
#include "test_support.h"

using namespace D2RAccess::HireNews;

int main() {
	const Hired annor{"Annor", 220};
	Wait wait;
	wait.Chose(annor, {1000, {}});
	Check(wait.Holds(false, 10) && !wait.Holds(true, 10), "the list shut, what follows waits; open, nothing was ordered");
	Check(!wait.Update({1000, {}}, false, true, 10), "nothing yet");
	Check(!wait.Update({780, {}}, false, true, 20) && !wait.Update({1000, 7u}, false, true, 30), "neither the gold alone nor the mercenary alone");
	auto hired = wait.Update({780, 7u}, false, true, 40);
	Check(hired && hired->name == "Annor" && hired->price == 220 && !wait.Pending(), "both are the hiring, told once");
	Check(!wait.Update({780, 7u}, false, true, 50), "and not again");

	wait.Chose(annor, {1000, 7u});
	Check(!wait.Update({1000, 7u}, true, true, 10) && wait.Pending(), "under the question whether to replace it nothing is waited for");
	Check(!wait.Update({780, 7u}, false, true, 20), "the same one is none hired");
	Check(wait.Update({780, 9u}, false, true, 30).has_value(), "another one is");

	wait.Chose(annor, {219, {}});
	Check(!wait.Pending() && !wait.Holds(false, 0), "what the gold cannot pay for is refused by the game, and nothing waits");
	wait.Chose(annor, {-1, {}});
	Check(!wait.Pending(), "nor where the gold is unread");

	wait.Chose(annor, {1000, {}});
	Check(!wait.Update({700, 7u}, false, true, 10) && wait.Pending(), "another sum gone is not this price");
	Check(wait.Holds(false, 10 + AnswerMs - 1) && !wait.Holds(false, 10 + AnswerMs), "what follows is held no longer than a server's answer takes");
	Check(wait.Update({780, 7u}, false, true, 10 + 2 * AnswerMs).has_value(), "an answer later than that is still told");

	wait.Chose(annor, {1000, {}});
	Check(!wait.Update({1000, {}}, false, false, 10) && !wait.Pending(), "the conversation over, it came to nothing");

	wait.Chose({"", {}}, {100, {}});
	hired = wait.Update({40, 7u}, false, true, 10);
	Check(hired && hired->name.empty() && !hired->price, "an unknown name and price are left out, not guessed");
	Passed();
}
