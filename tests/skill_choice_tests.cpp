#include "skill_choice.h"
#include "test_support.h"

using namespace D2RAccess::SkillChoice;

int main() {
	Request request;
	Check(request.Tick(true, false, false, 1000) == Answer::None, "nothing asked, nothing answered");
	request.Ask(0, 1000);
	Check(request.Active(), "Attack, skill 0, is a choice too");
	Check(request.Tick(true, true, false, 1050) == Answer::None, "a skill the hand had all along waits for the list to shut");
	Check(request.Tick(true, false, false, 1150) == Answer::Held && !request.Active(), "the list shut and the hand has it: said, once");
	request.Ask(36, 2000);
	Check(request.Tick(false, false, false, 2150) == Answer::None, "the list shuts before the hand has it");
	Check(request.Tick(true, false, false, 2200) == Answer::Held, "said as the hand has it");
	request.Ask(36, 3000);
	Check(request.Tick(false, true, false, 3000 + AnswerMs) == Answer::Refused && !request.Active(), "never taken: refused, not silent");
	request.Ask(36, 5000);
	Check(request.Tick(false, true, true, 5000 + AnswerMs) == Answer::None, "the click is made as the key comes up, and the time runs from there");
	Check(request.Tick(true, true, false, 5000 + 2 * AnswerMs) == Answer::Held, "a list that stays open is not waited for for ever");
	Passed();
}
