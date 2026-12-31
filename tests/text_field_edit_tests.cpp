#include "test_support.h"
#include "text_field_edit.h"

int main() {
	using namespace D2RAccess::TextField;
	Check(Classify("ab", "ab").kind == EditKind::None, "no change says nothing");
	const Edit added = Classify("ab", "abc");
	Check(added.kind == EditKind::Added && added.text == "c", "an appended key is echoed");
	const Edit pasted = Classify("", "xyz");
	Check(pasted.kind == EditKind::Added && pasted.text == "xyz", "several appended characters are echoed together");
	Check(Classify("ab", "ab ").text == " ", "an appended space is reported as a single space");
	const Edit removed = Classify("abc", "ab");
	Check(removed.kind == EditKind::Removed && removed.text == "c", "a deletion names what was removed");
	const Edit replaced = Classify("abc", "xy");
	Check(replaced.kind == EditKind::Replaced && replaced.text == "xy", "a wholesale change reads the new contents");
	const Edit within = Classify("Natsha", "Natasha"), out = Classify("Natasha", "Natsha");
	Check(within.kind == EditKind::Added && within.text == "a", "a letter typed in the middle is echoed alone");
	Check(out.kind == EditKind::Removed && out.text == "a", "and one deleted there is named alone");
	Check(Classify("aa", "aaa").text == "a" && Classify("bc", "abc").text == "a", "a doubled letter and one at the start too");
	Check(Classify("abc", "axc").kind == EditKind::Replaced && Classify("abc", "axc").text == "axc", "a letter for another is a change of the whole");
	Check(Classify("Zo\xC3\xAB", "Zo\xC3\xA9\xC3\xAB").text == "\xC3\xA9" && Classify("\xC3\xA9", "\xC3\xAB").text == "\xC3\xAB", "a character is never cut in two");
	Check(Characters("") == 0 && Characters("abc") == 3 && Characters("\xC3\xA9\xE4\xBD\xA0") == 2, "a character is one however many bytes it takes");
	Check(CountWords(1) == "1 character" && CountWords(8) == "8 characters", "a password is said by its length");
	Check(At("Nat asha", 0) == "N" && At("Nat asha", 3) == "space" && At("Nat asha", 7) == "a", "the character the caret came to");
	Check(At("Nat asha", 8) == "Blank" && At("", 0) == "Blank" && At("Nat", 99) == "Blank", "and behind the last there is none");
	Check(At("Zo\xC3\xAB!", 2) == "\xC3\xAB" && At("Zo\xC3\xAB!", 3) == "!", "counted in characters, not bytes");
	{
		using enum CaretKey;
		CaretKeys keys;
		Check(keys.Next(None, false) == None, "no key, no answer");
		Check(keys.Next(Moves, false) == None && keys.Next(None, false) == None && keys.Next(None, false) == Moves && keys.Next(None, false) == None,
			"Left is answered once the game has had it");
		Check(keys.Next(Takes, false) == None && keys.Next(None, true) == None && keys.Next(None, false) == None && keys.Next(None, false) == None,
			"Backspace that took a letter is answered by the letter");
		Check(keys.Next(Takes, false) == None && keys.Next(None, false) == None && keys.Next(None, false) == Takes, "one that found none to take is told apart");
		Check(keys.Next(Moves, false) == None && keys.Next(Moves, false) == None && keys.Next(None, false) == None && keys.Next(None, false) == Moves,
			"a held key is answered where it stops");
	}
	Passed();
}
