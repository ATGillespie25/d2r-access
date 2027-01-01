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
	for (const char* wrong : {"", " ", "do", "do ", " do act", "do  act", "do act ", "do Act", "do act now", "settle now", "settle ", "DO act", "secret", "quiet now", "walked", "type", "do ../x"})
		Check(Parse(wrong) == Command{}, std::string("no command: \"") + wrong + "\"");
	Check(Word(Verb::Settle) == "settle" && Word(Verb::Unknown) == "unknown", "each is called in the log what it is called on the pipe");

	Check(Parse("console help cheats 2") == Command{Verb::Console, "help cheats 2"} && Parse("look") == Command{Verb::Look, ""}, "a line for the loader's console, and a look around");
	for (const char* line : {"access-say probe", "access-skill-text soak 1000", "help", "help cheats sethealth", "goto 2", "goto 2,5100,4980", "heal", "clearitems", "clearcorpses", "spawnloc 5100,4980",
		"cheat sethealth 20", "cheat mspawn fallen1,1,None @ 5100,4980", "cheat monster fallen1,2", "cheat spawn cst,num=1", "cheat skillTestCleanup"})
		Check(MayConsole(line), std::string("may be sent: ") + line);
	// Settings of the loader, on or off or saved; what rewrites the character; what writes a file or ends the game; operators.
	for (const char* line : {"", " ", "cheat", "cheat ", "cheat  sethealth 20", " help", "cheat freeze 1", "cheat monfreeze 1", "cheat god", "god", "god 1", "cheat easykill", "easykill",
		"cheat invincible", "cheat mongod", "cheat stamina", "cheat savecheatitems 1", "savecheatitems 1", "cheat spawnmode", "cheat expansion 1", "cheat class a", "class a",
		"cheat normalitemsonly", "cheat uio", "cheat champions", "cheat ethereal 1", "cheat sockets 3", "cheat itemspawnlevel 5", "itemspawnlevel 5", "cheat testtreasure mon=1", "cheat save x",
		"cheat crash", "debug crash", "debug_mode", "debug info 1", "compilebins", "d2rl compile", "op name", "deop name", "speedup 500", "revealmap", "access-dump-code", "access-dump-code image",
		"access-items", "hunter2", "cheat hunter2", "help; god", "heal\"", "goto 2\tgod", "Heal"})
		Check(!MayConsole(line), std::string("is never sent: ") + line);
	Check(!MayConsole("help " + std::string(200, 'a')), "nor one that is too long");
	Check(Parse("console hunter2") == Command{Verb::Console, ""} && Parse("create hunter2") == Command{Verb::Create, ""}, "what may not be sent is not kept: it may be anything");
	Check(Parse("console") == Command{} && Parse("console ") == Command{} && Parse("create") == Command{} && Parse("look x") == Command{}, "and the rules for a name hold");

	Check(Parse("create normal cst bag") == Command{Verb::Create, "normal cst bag"}, "an item to make");
	Check(Parse("make monster fallen1 up 10") == Command{Verb::Make, "monster fallen1 up 10"} && Parse("make bag full") == Command{Verb::Make, "bag full"}, "a set-up");
	Check(Parse("make hunter2") == Command{Verb::Make, ""} && Parse("make") == Command{}, "one that is none is not kept");
	const auto carried = ParseItem("normal cst bag"), rune = ParseItem("unique r01 bag");
	Check(carried && carried->quality == Item::Quality::Normal && carried->code == std::array<char, 4>{'c', 's', 't', ' '}, "its code is filled up as the tables have it");
	Check(rune && rune->quality == Item::Quality::Unique && rune->code == std::array<char, 4>{'r', '0', '1', ' '}, "and its quality read");
	for (const char* wrong : {"", "normal", "normal cst", "normal cst ", "cst bag", "good cst bag", "normal cstxx bag", "normal  bag", "normal c-t bag", "normal cst bag now", "Normal cst bag",
		"normal cst ground", "normal cst 5100,4980"})
		Check(!ParseItem(wrong), std::string("no item: ") + wrong);

	Check(FindKey("enter") && FindKey("enter")->code == 0x0D && FindKey("left")->extended && !FindKey("space")->extended, "the keys have Windows' codes");
	for (const char* none : {"a", "", "f4", "p", "m", "n", "5", "control", "Enter"}) Check(!FindKey(none), std::string("no key to press: ") + none);

	for (const char* key : {"1", "2", "3", "4"}) Check(FindKey(key) && FindKey(key)->code == key[0], "the belt's keys too");
	for (const auto& row : D2RAccess::KeyBindings::Rows()) Check(!FindKey(row.key.id), std::string("a key's name is no action's: ") + std::string(row.key.id));
	for (const char* text : {"Anna", "hello, you", "a_b-c 12"}) Check(Parse(std::string("type ") + text) == Command{Verb::Type, text}, std::string("a text: ") + text);
	for (const char* wrong : {"/players 8", "a/b", "`", "a.b", "god;", "\xE4"}) {
		const auto command = Parse(std::string("type ") + wrong);
		Check(command == Command{Verb::Type, ""}, "what might be an order, or is no plain letter, is no text and is not kept");
	}
	Check(!IsText("") && !IsText(std::string(201, 'a')), "nor is nothing, or too much");
	Check(Shown({Verb::Type, "hunter2"}) == "type 7 characters" && Shown({Verb::Press, "enter"}) == "press enter" && Shown({Verb::Settle, ""}) == "settle", "the log never has a text");
	Check(Distance("12") == 12 && !Distance("0") && !Distance("-3") && !Distance("201") && !Distance("x") && !Distance("3x") && !Distance(""), "a distance");

	const std::vector<std::string> none, menu{"MainMenuPanel"}, bag{"PlayerInventoryPanel", "HUDPanel"};
	Check(Near(none, "", "", false) == Others::None && Near(menu, "CreateCharacter", "ListItem0", true) == Others::None && Near(bag, "Slot", "", false) == Others::None, "play alone is free");
	Check(Near(menu, "TCP", "", true) == Others::Button, "the button of the multiplayer window is told by the game's focus");
	Check(Near(menu, "ListItem0", "TCP", false) == Others::Button, "and by the mod's cursor, which the focus may follow later");
	for (const char* panel : {"D2RLoaderMultiplayerPanel", "PartyPanel", "TradeLayout", "ChatPanel"})
		Check(Near(std::vector<std::string>{"HUDPanel", panel}, "", "", false) == Others::Open && Near(std::vector<std::string>{panel}, "TCP", "TCP", false) == Others::Open,
			std::string("other people are near with ") + panel);

	for (const char* key : {"space", "enter", "escape", "tab", "up", "down", "left", "right"}) {
		const std::string name(key);
		Check(MayPress(Others::None, *FindKey(key), false), name + " is free in play alone");
		Check(MayPress(Others::Button, *FindKey(key), true) == (name != "space" && name != "enter"), name + " on the button: only what presses it is refused");
		Check(MayPress(Others::Open, *FindKey(key), true) == (name == "escape"), name + " over an open window: only what shuts it");
	}
	const std::vector<std::string> chat{"HUDPanel", "ChatPanel"}, trade{"ChatPanel", "TradeLayout"};
	Check(Near(chat, "", "", true) == Others::OwnChat && Near(chat, "", "", false) == Others::Open && Near(trade, "", "", true) == Others::Open, "the chat of a player who is alone is nobody else's");
	Check(MayPress(Others::OwnChat, *FindKey("enter"), true) && !MayDo(Others::OwnChat, "act"), "keys go there, and no action");
	for (const auto others : {Others::None, Others::Button, Others::OwnChat, Others::Open}) {
		Check(MayType(others, true) == (others == Others::None || others == Others::OwnChat) && !MayType(others, false), "text goes only where a text has the keys and nobody else reads it");
		for (const char* key : {"backspace", "delete", "home", "end"}) Check(!MayPress(others, *FindKey(key), false), std::string(key) + " is a text's alone");
	}
	Check(MayPress(Others::None, *FindKey("delete"), false, true) && !MayPress(Others::None, *FindKey("backspace"), false, true) && !MayPress(Others::Open, *FindKey("delete"), false, true),
		"on a character of the test's the delete key goes too, and no other of a text's");
	// Every action there is: one that is new is refused on the button until it is known to do no harm there.
	const std::set<std::string> moves{"keyboard-target-next", "keyboard-target-previous", "jump-enemy-nearest", "keyboard-stop", "keyboard-repeat",
		"jump-loot-next", "describe", "describe-shift", "keyboard-read-previous", "keyboard-read-next", "keyboard-read-first", "keyboard-read-last", "keyboard-compare-item",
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
