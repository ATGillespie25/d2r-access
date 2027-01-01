// What a test waits for while it holds a key (held_key_watch.h).
#include "held_key_watch.h"
#include "test_support.h"

using namespace D2RAccess::HeldKeyWatch;

int main() {
	Walk walk(5);
	Check(!walk.Next(Place{10, 10}) && !walk.Next(Place{13, 10}) && !walk.Next(std::nullopt), "not there yet");
	Check(walk.Next(Place{13, 14}) == "walked 5 from 10,10 to 13,14", "as far as asked, in a straight line from where it began");

	Walk stuck(5);
	(void)stuck.Next(Place{1, 1});
	(void)stuck.Next(Place{2, 1});
	unsigned updates = 0;
	std::optional<std::string> answer;
	while (!answer) { answer = stuck.Next(Place{2, 1}); ++updates; }
	Check(answer == "stands after 1 from 1,1 to 2,1" && updates == Walk::StandingUpdates, "a character that stays where it is stands");

	Walk blind(5);
	updates = 0;
	for (answer.reset(); !answer; ++updates) answer = blind.Next(std::nullopt);
	Check(answer->starts_with("error") && updates == Walk::StandingUpdates + 1, "one that can't be seen is an error, and no endless wait");

	Quiet quiet(1000);
	Check(!quiet.Next(5000, 1, false) && !quiet.Next(5999, 1, false) && quiet.Next(6000, 1, false), "nothing said for so long");
	Check(!quiet.Next(6100, 2, false) && !quiet.Next(7000, 2, true) && !quiet.Next(7999, 2, false) && quiet.Next(8000, 2, false), "a line begins it anew, and so does one that still goes on");
	Passed();
	return 0;
}
