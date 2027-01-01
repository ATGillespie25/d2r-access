#include "test_support.h"
#include "text_field_edit.h"

#include <optional>

using namespace D2RAccess::TextField;

namespace {
// The same answers however long an update takes.
void AKeyIsAnswered(uint64_t each) {
	using enum CaretKey;
	CaretKeys keys;
	uint64_t now = 1000;
	const auto next = [&](CaretKey pressed, bool changed, std::optional<size_t> caret) { now += each; return keys.Next({pressed, changed, caret}, now); };
	// How long a key without an effect takes to be answered; 0 for never.
	const auto waits = [&](CaretKey key, std::optional<size_t> caret) -> uint64_t {
		const uint64_t from = now;
		for (int update = 0; update < 100; ++update) if (next(None, false, caret) == key) return now - from;
		return 0;
	};
	Check(next(None, false, 3) == None, "no key, no answer");
	Check(next(Moves, false, 2) == Moves && !waits(Moves, 2), "Left is answered as the caret moves, and once");
	Check(next(Moves, false, 2) == None && next(None, false, 1) == Moves && !waits(Moves, 1), "also when the game has it an update later");
	Check(next(Moves, false, 1) == None, "a caret that stays may yet move");
	const uint64_t stood = waits(Moves, 1);
	Check(stood >= CaretKeys::Ms && stood < 300 && !waits(Moves, 1), "and at an end of the text is answered where it stands");
	Check(next(Moves, false, std::nullopt) == None && waits(Moves, std::nullopt), "as is one that can't be read");
	Check(next(None, false, 3) == None && next(Takes, false, 3) == None && next(None, true, 2) == None && !waits(Takes, 2),
		"Backspace that took a letter is answered by the letter");
	Check(next(Takes, false, 0) == None && waits(Takes, 0) >= CaretKeys::Ms, "one that found none to take is told apart");
	Check(next(None, false, 4) == None && next(None, false, 2) == None, "a click in the text is no key");
	Check(next(Moves, false, 1) == Moves && next(Moves, false, 0) == Moves && next(Moves, false, 0) == None && next(Moves, false, 0) == None && waits(Moves, 0),
		"a held key is answered at each character, and at the end once it is let go");
}
}

int main() {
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
	for (const uint64_t each : {7u, 16u, 143u}) AKeyIsAnswered(each); // 144, 60 and 7 updates a second
	Passed();
}
