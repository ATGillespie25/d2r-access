// What a runner may ask of test mode, and what is refused (test_command.h).
#include "test_command.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess::TestCommand;

int main() {
	Check(Parse("do jump-exit-next") == Command{Verb::Do, "jump-exit-next"}, "an action by its name");
	Check(Parse("hold auto-walk") == Command{Verb::Hold, "auto-walk"} && Parse("release auto-walk") == Command{Verb::Release, "auto-walk"}, "held and let go");
	Check(Parse("press enter") == Command{Verb::Press, "enter"}, "a key of the game's own");
	Check(Parse("settle") == Command{Verb::Settle, ""} && Parse("status") == Command{Verb::Status, ""} && Parse("names") == Command{Verb::Names, ""}, "the ones without a name");
	for (const char* wrong : {"", " ", "do", "do ", " do act", "do  act", "do act ", "do Act", "do act now", "settle now", "settle ", "DO act", "type secret", "secret", "do ../x"})
		Check(Parse(wrong) == Command{}, std::string("no command: \"") + wrong + "\"");
	Check(Word(Verb::Settle) == "settle" && Word(Verb::Unknown) == "unknown", "each is called in the log what it is called on the pipe");

	Check(FindKey("enter") && FindKey("enter")->code == 0x0D && FindKey("left")->extended && !FindKey("space")->extended, "the keys have Windows' codes");
	for (const char* none : {"a", "1", "", "f4", "alt", "control", "delete", "Enter"}) Check(!FindKey(none), std::string("no key to press: ") + none);

	const std::vector<std::string> none, menu{"MainMenuPanel"}, bag{"PlayerInventoryPanel", "HUDPanel"};
	Check(!ReachesOthers(none, "") && !ReachesOthers(menu, "CreateCharacter") && !ReachesOthers(bag, "Slot"), "play alone is free");
	Check(ReachesOthers(menu, "TCP"), "the button of the multiplayer window is not pressed");
	for (const char* panel : {"D2RLoaderMultiplayerPanel", "PartyPanel", "TradeLayout", "ChatPanel"})
		Check(ReachesOthers(std::vector<std::string>{"HUDPanel", panel}, ""), std::string("nothing is pressed over ") + panel);
	Passed();
	return 0;
}
