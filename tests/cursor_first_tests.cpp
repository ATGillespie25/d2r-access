#include "cursor_first.h"
#include "test_support.h"

using namespace D2RAccess::CursorFirst;

int main() {
	Check(Waits({.engaged = true, .parts = true, .cursor = 7, .focus = 9, .behind = true}), "the tab was turned, and the character behind the window has the game's focus");
	Check(Waits({.engaged = true, .parts = true, .focus = 9, .main = true}), "back from making a character, the cursor is on its way to Create New");
	Check(!Waits({.engaged = true, .parts = true, .cursor = 9, .focus = 9, .behind = true, .main = true}), "where the cursor is, the focus is told");
	Check(!Waits({.engaged = false, .parts = true, .focus = 9, .behind = true, .main = true}), "with a pad the focus is where the player is");
	Check(!Waits({.engaged = true, .parts = false, .focus = 9, .main = true}), "in no set order the readers name what they find");
	Check(!Waits({.engaged = true, .parts = true, .cursor = 7, .focus = 9}), "another menu keeps its readers");
	Passed();
}
