// What a runner may ask of test mode, and what is refused (test_command.h).
#include "key_bindings.h"
#include "test_command.h"
#include "test_support.h"

#include <set>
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
	Check(Near(none, "", "") == Others::None && Near(menu, "CreateCharacter", "ListItem0") == Others::None && Near(bag, "Slot", "") == Others::None, "play alone is free");
	Check(Near(menu, "TCP", "") == Others::Button, "the button of the multiplayer window is told by the game's focus");
	Check(Near(menu, "ListItem0", "TCP") == Others::Button, "and by the mod's cursor, which the focus may follow later");
	for (const char* panel : {"D2RLoaderMultiplayerPanel", "PartyPanel", "TradeLayout", "ChatPanel"})
		Check(Near(std::vector<std::string>{"HUDPanel", panel}, "", "") == Others::Open && Near(std::vector<std::string>{panel}, "TCP", "TCP") == Others::Open,
			std::string("other people are near with ") + panel);

	for (const char* key : {"space", "enter", "escape", "tab", "up", "down", "left", "right"}) {
		const std::string name(key);
		Check(MayPress(Others::None, *FindKey(key)), name + " is free in play alone");
		Check(MayPress(Others::Button, *FindKey(key)) == (name != "space" && name != "enter"), name + " on the button: only what presses it is refused");
		Check(MayPress(Others::Open, *FindKey(key)) == (name == "escape"), name + " over an open window: only what shuts it");
	}
	// Every action there is: one that is new is refused on the button until it is known to do no harm there.
	const std::set<std::string> moves{"keyboard-target-next", "keyboard-target-previous", "jump-enemy-nearest", "keyboard-stop", "keyboard-repeat",
		"jump-loot-next", "keyboard-read-previous", "keyboard-read-next", "keyboard-read-first", "keyboard-read-last", "keyboard-compare-item",
		"keyboard-compare-equipped", "keyboard-stash-page-previous", "keyboard-stash-page-next", "keyboard-usable-next", "keyboard-usable-previous"};
	size_t allowed = 0;
	for (const auto& row : D2RAccess::KeyBindings::Rows()) {
		const std::string id(row.key.id);
		Check(MayDo(Others::None, id) && !MayDo(Others::Open, id), id + " is free in play alone and refused over an open window");
		const bool may = MayDo(Others::Button, id);
		Check(may == moves.contains(id), id + " on the button");
		allowed += may;
	}
	Check(allowed == moves.size(), "each of those that move is there");
	for (const char* click : {"skill-four", "skill-five", "skill-four-in-place", "skill-list-left", "keyboard-click-control", "keyboard-right-click-alt", "act", "nothing-such"})
		Check(!MayDo(Others::Button, click), std::string("never on the button: ") + click);
	Passed();
	return 0;
}
