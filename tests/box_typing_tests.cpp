#include "box_typing.h"
#include "test_support.h"

using namespace D2RAccess::BoxTyping;

namespace {
constexpr uintptr_t Box = 7, Other = 8;
// A session in which letters already go into Box.
Session Started() {
	Session session;
	(void)session.Begin(Box, 1000);
	Check(session.Next({.box = Box, .takesKeys = true, .now = 1010}).say == Say::Typing, "typing is said once the game takes keys");
	return session;
}
}

int main() {
	{
		Session session;
		Check(!session.Typing() && session.Next({.box = Box, .takesKeys = true, .now = 1}).say == Say::Nothing, "standing on a box starts nothing");
		Check(session.Begin(Box, 1000).focus && !session.Typing(), "Enter asks the game for its focus, and nothing is said yet");
		const auto wait = session.Next({.box = Box, .now = 1100});
		Check(wait.focus && wait.say == Say::Nothing && !session.Typing(), "a box that has not taken it is asked again, in silence");
		Check(session.Next({.box = Box, .now = 1000 + FocusMs}).say == Say::Refused && !session.Box(), "one that never takes it is said to refuse, and never \"Typing\"");
		Check(session.Begin(Box, 2000).focus, "and Enter tries again");
	}
	{
		auto session = Started();
		Check(session.Typing() && session.Next({.box = Box, .takesKeys = true, .now = 1020}).say == Say::Nothing, "said once");
		Check(!session.Begin(Box, 1030).focus && session.Typing(), "begun twice, it goes on");
		auto lost = session.Next({.box = Box, .now = 2000});
		Check(lost.focus && lost.say == Say::Nothing && session.Typing(), "focus the form moved away is taken back in silence");
		Check(session.Next({.box = Box, .takesKeys = true, .now = 2050}).say == Say::Nothing, "and with it back nothing is said");
		Check(session.Next({.box = Box, .now = 3000}).focus, "a second loss has its own time");
		Check(session.Next({.box = Box, .now = 3000 + FocusMs}).say == Say::Stopped && !session.Typing(), "lost for good, the player hears that it stopped");
	}
	{
		auto session = Started();
		Check(session.Next({.box = Other, .takesKeys = true, .now = 1100}).say == Say::Nothing && !session.Typing(), "the cursor going on ends it");
	}
	{
		auto session = Started();
		Check(session.Next({.box = Box, .takesKeys = true, .typed = 1, .now = 1100}).say == Say::Nothing, "a letter is given time");
		Check(session.Next({.box = Box, .takesKeys = true, .changes = 1, .now = 1120}).say == Say::Nothing, "its change answers it");
		Check(!session.Waits(1120), "an answered letter is owed nothing");
		Check(session.Next({.box = Box, .takesKeys = true, .changes = 1, .now = 1100 + AnswerMs}).say == Say::Nothing, "and nothing more is owed");
		(void)session.Next({.box = Box, .takesKeys = true, .changes = 1, .typed = 1, .now = 2000});
		Check(session.Waits(2000) && !session.Waits(2000 + AnswerMs), "a letter is owed an answer for the game's time");
		Check(session.Next({.box = Box, .takesKeys = true, .changes = 1, .now = 2000 + AnswerMs}).say == Say::NotTaken, "a letter that changes nothing was not accepted");
		Check(session.Next({.box = Box, .takesKeys = true, .changes = 1, .now = 9000}).say == Say::Nothing, "which is said once");
		(void)session.Next({.box = Box, .takesKeys = true, .changes = 1, .pasted = 1, .now = 10000});
		Check(session.Next({.box = Box, .takesKeys = true, .changes = 1, .now = 10000 + AnswerMs}).say == Say::NotPasted, "nor did a paste of nothing pass in silence");
		(void)session.Next({.box = Box, .takesKeys = true, .readable = false, .changes = 1, .typed = 1, .now = 20000});
		Check(session.Next({.box = Box, .takesKeys = true, .readable = false, .changes = 1, .now = 20000 + AnswerMs}).say == Say::Nothing,
			"of a box whose text cannot be read nothing is claimed");
	}
	Passed();
}
