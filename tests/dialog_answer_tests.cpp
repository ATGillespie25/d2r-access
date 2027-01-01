#include "dialog_answer.h"
#include "test_support.h"

using namespace D2RAccess::DialogAnswer;

int main() {
	for (const auto panel : {"ConfirmationModal", "DeleteCharacterModal", "DropGoldModal", "DismissableModal", "CharacterDifficultyModal", "D2RLoaderTutorialPanel"})
		Check(Is(panel), std::string(panel) + " is a dialog");
	for (const auto panel : {"MainMenuPanel", "CharacterSelectPanel", "NpcDialogPanel", "DropdownListContents", ""})
		Check(!Is(panel), std::string(panel) + " is not");

	Check(!Lands(LandMs - 1, true, true) && Lands(LandMs, true, true) && !Lands(LandMs, true, false), "the cursor lands on a question's answer once the question was said");
	Check(Lands(LandMs, false, false) && Lands(LandAnywayMs, true, false), "on a dialog with a title at once, and on one nobody read in the end");

	Check(Ours({.moved = true, .thing = true, .button = true}), "on a button the arrows went to, Enter is that button");
	Check(!Ours({.button = true}), "in a game, with nothing touched it is the game's");
	Check(Ours({.button = true, .frontEnd = true}), "on the main menu it begins with the character just named, touched or not (2026-12-29)");
	Check(!Ours({.frontEnd = true}) && !Ours({.box = true, .button = true, .frontEnd = true}), "but with the cursor nowhere, on a text or in a box it is the game's there too");
	Check(Ours({.moved = true, .thing = true}) && Decide({.stayed = true}) == Answer::NoButton,
		"on a text the arrows went to it is the cursor's and answers with nothing: left to the game it opened the chat from a resistance of the character sheet");
	Check(!Ours({.thing = true}) && !Ours({.moved = true}), "a text the menu was entered on, or a cursor that is nowhere, leaves it to the game");
	for (const bool moved : {false, true}) for (const bool thing : {false, true}) for (const bool button : {false, true})
		Check(Ours({.moved = moved, .thing = thing, .button = button, .items = true, .game = true}),
			"over the bag, the stash or a trade Enter never reaches the game, whose chat it opened");
	Check(Ours({.thing = true, .game = true}), "nor on a text a menu was entered on");
	Check(!Ours({.thing = true, .button = true, .game = true}) && !Ours({.game = true}),
		"a button nothing was moved to, and a cursor that is nowhere beside no bag, are the game's as before");
	Check(!Ours({.box = true, .items = true, .game = true}), "a line of chat over the bag keeps its Enter");
	Check(!Ours({.moved = true, .thing = true, .items = true, .game = true, .asked = true}),
		"under a shop's question Enter is the game's, which answers it");
	Check(Presses(true, true, true) && !Presses(true, true, false) && Presses(true, false, false) && !Presses(false, true, true),
		"over the bag a button is pressed once the player has moved to it");
	Check(!Ours({.box = true, .moved = true, .button = true}) && !Ours({.dialog = true, .box = true}), "a box being typed in has it first, in a dialog too");
	Check(Ours({.onBox = true}) && Ours({.onBox = true, .items = true}) && !Ours({.box = true, .onBox = true}), "on a box Enter begins the typing, and in it the box has Enter");
	Check(Ours({.sealed = true}) && !Ours({.box = true, .sealed = true}), "from the multiplayer window no Enter reaches the character list behind it");
	Check(Ours({.dialog = true}) && Ours({.dialog = true, .items = true}), "a dialog's is never the game's, whatever the cursor is on");
	Check(Ours({.choice = true, .items = true}), "nor is a choice of townsfolk, over a shop as well");
	for (const bool dialog : {false, true}) for (const bool box : {false, true}) for (const bool items : {false, true})
		Check(Ours({.list = true, .dialog = dialog, .box = box, .items = items}), "under the mod's own settings list the game hears no Enter, whatever the menu is");

	Keeper keeper;
	auto verdict = keeper.Feed(true, true, false);
	Check(verdict.keep && verdict.pressed, "over a dialog the press is the cursor's, and the game hears nothing");
	verdict = keeper.Feed(true, true, true);
	Check(verdict.keep && !verdict.pressed, "held, it answers once");
	Check(keeper.Feed(false, true, true).keep, "held on after the dialog has shut, it does nothing to the menu under it");
	Check(keeper.Feed(false, false, false).keep, "its coming up is kept too");
	verdict = keeper.Feed(false, true, false);
	Check(!verdict.keep && !verdict.pressed && verdict.left, "with no dialog Enter is the game's, and noted");
	verdict = keeper.Feed(true, true, true);
	Check(verdict.keep && !verdict.pressed, "a key held as a dialog opens answers nothing, and does not reach it");
	Check(!keeper.Feed(true, false, false).keep, "but the game hears it come up, as it heard it go down");

	Check(Decide({.stayed = true, .button = true}) == Answer::Press, "on a button, Enter is that button");
	Check(Decide({.stayed = false, .button = true}) == Answer::NoButton, "a button the cursor came to with the dialog itself was not the answer meant");
	Check(Decide({.stayed = true, .button = false}) == Answer::NoButton, "on a box or a text it answers nothing");
	Check(Decide({.stayed = true, .button = true, .enabled = false}) == Answer::Unavailable, "a button switched off is said to be");
	Check(Decide({.stayed = true, .button = true, .busy = true}) == Answer::Wait, "while a click is under way there is no second");
	Check(Decide({.stayed = true, .box = true}) == Answer::Type, "on a box, Enter types in it");
	Check(Decide({.stayed = false, .box = true}) == Answer::NoButton, "but not in one the cursor was only just put on");
	Check(Decide({.stayed = true, .box = true, .enabled = false}) == Answer::Unavailable, "nor in one switched off");
	Passed();
}
