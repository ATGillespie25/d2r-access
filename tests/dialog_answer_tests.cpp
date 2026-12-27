#include "dialog_answer.h"
#include "test_support.h"

using namespace D2RAccess::DialogAnswer;

int main() {
	for (const auto panel : {"ConfirmationModal", "DeleteCharacterModal", "DropGoldModal", "DismissableModal", "CharacterDifficultyModal", "D2RLoaderTutorialPanel"})
		Check(Is(panel), std::string(panel) + " is a dialog");
	for (const auto panel : {"MainMenuPanel", "CharacterSelectPanel", "NpcDialogPanel", "DropdownListContents", ""})
		Check(!Is(panel), std::string(panel) + " is not");

	Check(Question("ConfirmationModal") && !Question("CharacterDifficultyModal"), "a question opens itself; a window with a title is named by it");

	Keeper keeper;
	auto verdict = keeper.Feed(true, true, false);
	Check(verdict.keep && verdict.pressed, "over a dialog the press is the cursor's, and the game hears nothing");
	verdict = keeper.Feed(true, true, true);
	Check(verdict.keep && !verdict.pressed, "held, it answers once");
	Check(keeper.Feed(false, true, true).keep, "held on after the dialog has shut, it does nothing to the menu under it");
	Check(keeper.Feed(false, false, false).keep, "its coming up is kept too");
	verdict = keeper.Feed(false, true, false);
	Check(!verdict.keep && !verdict.pressed, "with no dialog Enter is the game's");
	verdict = keeper.Feed(true, true, true);
	Check(verdict.keep && !verdict.pressed, "a key held as a dialog opens answers nothing, and does not reach it");
	Check(!keeper.Feed(true, false, false).keep, "but the game hears it come up, as it heard it go down");

	Check(Decide({.stayed = true, .button = true}) == Answer::Press, "on a button, Enter is that button");
	Check(Decide({.stayed = false, .button = true}) == Answer::NoButton, "a button the cursor came to with the dialog itself was not the answer meant");
	Check(Decide({.stayed = true, .button = false}) == Answer::NoButton, "on a box or a text it answers nothing");
	Check(Decide({.stayed = true, .button = true, .enabled = false}) == Answer::Unavailable, "a button switched off is said to be");
	Check(Decide({.stayed = true, .button = true, .busy = true}) == Answer::Wait, "while a click is under way there is no second");
	Passed();
}
