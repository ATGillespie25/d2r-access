#include "place_speech.h"
#include "test_support.h"

#include <string>
#include <utility>
#include <vector>

// The short lines are from the owner's sessions of 2026-12-27 and 2026-12-29, in the order they came.
namespace {
using namespace D2RAccess::PlaceSpeech;
struct Ear {
	Book book;
	std::vector<std::string> heard;
	void Say(const Line& line) { if (!line.text.empty()) heard.push_back((line.interrupt ? "" : "+") + line.text); }
	void Read(By by, const Place& place, std::string text, bool interrupt = true, std::string_view name = {}) {
		Say(book.Name(by, place, std::move(text), interrupt, name));
	}
	// The cursor comes to a place, and names it if no reader has by the time it asks.
	void Land(const Place& place, bool named) { book.Landed(place, named); }
	void Ask(const Place& place, const char* name) { if (!book.Named(place)) Read(By::Cursor, place, name); }
	std::string Take() {
		std::string all;
		for (const auto& line : heard) all += (all.empty() ? "" : " | ") + line;
		heard.clear();
		return all;
	}
};
constexpr Place Cell{10, 11, 8}, Next{10, 11, 9}, Talk{20, 21}, Row{30, 31}, Other{30, 32};

void NameThenLanding() {
	Ear ear;
	// An item laid down: the readout has it 100 ms before the cursor is placed again.
	ear.Land(Cell, false);
	ear.Read(By::Readout, Cell, "Row 4, column 9");
	ear.Read(By::Readout, Cell, "Scroll of Town Portal", false);
	ear.Land(Cell, ear.book.Named(Cell, "Scroll of Town Portal"));
	ear.Ask(Cell, "Scroll of Town Portal");
	Check(ear.Take() == "Row 4, column 9 | +Scroll of Town Portal", "an item laid down under the cursor is named once");
	// Taken up again, the cell holds something else, whatever was said of it.
	Check(!ear.book.Named(Cell, "Row 4, column 9"), "what the cell holds now was not said");
	ear.Land(Cell, false);
	ear.Ask(Cell, "Row 4, column 9");
	Check(ear.Take() == "Row 4, column 9", "so it is");
	// The pause menu comes back from the Chronicle: the focus's reader is 167 ms ahead of the cursor.
	ear.book.Forget();
	ear.Read(By::Readout, Row, "Chronicle");
	ear.Land(Row, ear.book.Named(Row));
	ear.Ask(Row, "Chronicle");
	Check(ear.Take() == "Chronicle", "a button come back to is named once");
	// A conversation opens on its first choice, said with the title.
	ear.book.Forget();
	ear.Read(By::Text, Talk, "Akara. talk", true, "talk");
	ear.Land(Talk, ear.book.Named(Talk));
	ear.Ask(Talk, "talk");
	Check(ear.Take() == "Akara. talk", "no second talk");
}

void Asked() {
	Ear ear;
	ear.Land(Row, false);
	ear.Read(By::Focus, Row, "YES, button");
	ear.Land(Other, false);
	ear.Land(Row, false);
	Check(!ear.book.Named(Row), "a step away and back asks for the name again");
	ear.Read(By::Focus, Row, "YES, button");
	Check(ear.Take() == "YES, button | YES, button", "and has it, however lately it was said");
	ear.book.Again(Row);
	ear.Read(By::Cursor, Row, "YES");
	Check(ear.Take() == "YES", "so does asking for it");
	ear.Read(By::Cursor, Row, "YES");
	Check(ear.Take() == "YES", "a reader may always repeat its own words");
}

void Twice() {
	Ear ear;
	ear.Land(Row, false);
	ear.Read(By::Focus, Row, "Return to Game, button");
	ear.Read(By::Readout, Row, "Return to Game");
	Check(ear.Take() == "Return to Game, button", "a second reader's shorter words are left out");
	ear.Read(By::Readout, Row, "Settings");
	Check(ear.Take() == "Settings", "other words in the same widget are a new name: the row was recycled");
	ear.Land(Other, false);
	ear.Read(By::Cursor, Other, "Scroll of Town Portal");
	ear.Read(By::Readout, Other, "Scroll of Town Portal. Row 4, column 10");
	Check(ear.Take() == "Scroll of Town Portal | +Row 4, column 10", "of longer words only the rest is said, behind the name");
	ear.Land(Cell, false);
	ear.Read(By::Readout, Cell, "Ring");
	ear.Land(Next, false);
	ear.Read(By::Focus, Next, "Ring");
	Check(ear.Take() == "Ring | Ring", "the same words on the next row are another place's");
	// Without the keyboard's cursor each reader keeps to its own account, as it always did.
	ear.book.Forget();
	ear.Read(By::Focus, Row, "Return to Game, button");
	ear.Read(By::Readout, Row, "Return to Game");
	Check(ear.Take() == "Return to Game, button | Return to Game", "on a controller nothing is left out");
	// The class under the cursor, and the game's message for it on the next update.
	ear.Land(Row, false);
	ear.Read(By::Cursor, Row, "Druid");
	ear.Read(By::Message, Row, "Druid");
	Check(ear.Take() == "Druid", "a class is named once");
	Check(ear.book.Name(By::Text, {}, "I am Akara.", true).text == "I am Akara." && ear.book.Named(Row), "words of no place change nothing");
}

void Headings() {
	Ear ear;
	std::string text = "Inventory. Belt. Empty";
	// Window, its tab as the game reports it, then what stands in it.
	ear.book.Window("Inventory");
	Check(ear.book.TabNews("Inventory").text.empty(), "a tab the window's title has named is not named again");
	Check(ear.book.TabNews("Inventory").text == "Inventory", "once");
	ear.book.Under("Inventory");
	Check(ear.book.Follows(text, Cell) && text == "Belt. Empty", "what is first read follows the title, without it");
	text = "Inventory";
	Check(ear.book.Follows(text, Cell) && text == "Inventory", "the rest of that place too, and the title alone is left whole");
	Check(!ear.book.Follows(text, Next) && !ear.book.Follows(text, Cell), "another place cuts it off, and it is over");
	ear.book.Under("1");
	text = "1. Ring";
	ear.book.Silent();
	Check(!ear.book.Follows(text, Cell) && text == "Ring", "once the reader is silent nothing waits behind a title, and it is still not repeated");
	text = "1. Amulet";
	Check(!ear.book.Follows(text, Next) && text == "1. Amulet", "another place says all of its own words");
	ear.book.Under("2");
	ear.book.HeadingHeard();
	Check(!ear.book.Follows(text, Cell), "nor does anything wait once its page was read");

	// A key turned to a tab: its name, then the game's report of the change, with the page beside it.
	const uint32_t before = ear.book.Headings();
	ear.book.Tab("Shared");
	const Line news = ear.book.TabNews("Shared. Page 1");
	Check(news.text == "Page 1" && !news.interrupt, "only what changed with it is said");
	Check(ear.book.HeadingIs("Shared") && !ear.book.HeadingIs("Personal") && ear.book.Headings() != before, "the tab is the heading now");
	ear.book.Window("Weapons");
	Check(ear.book.TabNews("Weapons and Armor").text == "Weapons and Armor" && ear.book.TabNews("Weapons").text.empty(),
		"the beginning of another tab's words is not that tab");
	ear.book.Tab("I");
	ear.book.Forget();
	Check(ear.book.HeadingIs("I") && ear.book.Follows(text, Row), "a menu closing takes no heading with it");
	ear.book.Reset();
	Check(!ear.book.HeadingIs("I") && !ear.book.Follows(text, Row), "another game does");
}

// 2026-12-30: "Belt", cut off by "Key 1, Empty" 0.3 s later, and "Act 1" cutting off "Den of Evil".
void OneLine() {
	Ear ear;
	ear.Land(Cell, false);
	ear.book.Owe("Belt");
	Check(ear.book.HeadingIs("Belt") && ear.Take().empty(), "a heading is not said on its own");
	ear.Read(By::Readout, Cell, "Key 1, Empty");
	Check(ear.Take() == "Belt. Key 1, Empty", "but with the place under it, in one line");
	ear.Land(Next, false);
	ear.Read(By::Readout, Next, "Key 2, Empty");
	Check(ear.Take() == "Key 2, Empty", "once");
	ear.Land(Cell, false);
	ear.book.Owe("Shared");
	ear.Read(By::Cursor, Cell, "Ring");
	ear.Read(By::Readout, Cell, "Shared. Ring. Row 1, column 1");
	Check(ear.Take() == "Shared. Ring | +Row 1, column 1", "a reader that begins with it too adds only the rest");
	ear.Land(Row, false);
	ear.book.Owe("Equipment");
	ear.Land(Other, false);
	ear.Read(By::Focus, Other, "Head. Empty");
	Check(ear.Take() == "Equipment. Head. Empty", "a step before it was said does not lose it");
	// A reader was there first, before anyone knew of the heading.
	ear.Read(By::Focus, Row, "Akara");
	ear.Land(Row, true);
	ear.book.Owe("Choices");
	Check(ear.book.TakeOwed() == "Choices" && ear.book.TakeOwed().empty(), "with nothing more to name it is there to be said by itself");
	ear.book.Owe("Choices");
	ear.book.Forget();
	ear.Read(By::Focus, Row, "Akara");
	Check(ear.Take() == "Akara | Akara", "a menu closed takes it along");
}

void Values() {
	Ear ear;
	ear.Land(Row, false);
	ear.Read(By::Focus, Row, "Music volume, slider, 5%");
	ear.book.Step(Row);
	Check(ear.book.Value(By::Focus, Row, "0%") && !ear.book.Owed(Row), "the reader that heard of the step says it, and the cursor owes nothing");
	ear.book.Step(Row);
	Check(ear.book.Owed(Row) && ear.book.Value(By::Cursor, Row, "0%"), "at the end of a slider the key still has its answer");
	Check(!ear.book.Value(By::Focus, Row, "0%"), "a reader that finds the same value a moment later leaves it out");
	Check(ear.book.Value(By::Focus, Row, "0%") && ear.book.Value(By::Focus, Row, "10%"), "but not what it finds itself");
	ear.book.Step(Row);
	ear.Read(By::Text, Row, "Music volume, 15%");
	Check(!ear.book.Owed(Row), "nor is a value owed that a reader said with the name");
}

void Service() {
	Ear ear;
	ear.Land(Row, false);
	ear.Read(By::Readout, Row, "Fire Bolt");
	ear.book.SpokenFor(Row);
	Check(ear.book.IsSpokenFor(Row) && !ear.book.IsSpokenFor(Other) && ear.book.Named(Row), "a key given to the skill was said: the skill's own words repeat it");
	ear.Land(Other, false);
	ear.Land(Row, false);
	Check(!ear.book.IsSpokenFor(Row), "come back to, the skill is read as ever");
	// "Placed in Row 1, column 3", and the item's own words a moment later (7 of 7, 2026-12-30).
	ear.Land(Cell, false);
	ear.Read(By::Cursor, Cell, "Row 1, column 3");
	ear.book.SpokenFor(Cell);
	ear.book.NowHolds(Cell, {});
	Check(ear.book.Words(Cell).empty() && ear.book.Named(Cell), "what the empty cell was called is not what it holds now");
	ear.book.NowHolds(Cell, "Scroll of Identify");
	Check(ear.book.Words(Cell) == "Scroll of Identify", "asked for, the item has its name");
}

void Words() {
	Check(Holds("YES, button", "YES") && Holds("Akara. talk", "talk") && Holds("trialsorc, Level 3 Sorceress", "trialsorc. Level 3 Sorceress")
		&& Holds("trialsorc.\r\nLevel 3", "trialsorc, Level 3") && Holds("Create.", "Create"), "a name is found however the reader joined it");
	Check(!Holds("Fire Bolts", "Fire Bolt") && !Holds("Akara. small talk", "talk") && !Holds("trialsorc, Level 30", "trialsorc. Level 3")
		&& !Holds("trialsorcLevel 3", "trialsorc. Level 3") && !Holds("trial", "trialsorc") && !Holds("Druid", "") && !Holds(", ", ". "),
		"but not in another word, nor nothing at all");
}

// Shift+A on a buckler, 2026-12-30: "Equipped: Buckler", and the next item cut it off, though no key had asked for that.
void ByItself() {
	Ear ear;
	ear.Land(Cell, false);
	ear.Read(By::Readout, Cell, "Buckler");
	ear.Land(Next, false);
	ear.book.ByItself();
	ear.Read(By::Readout, Next, "Amulet. Unidentified");
	Check(ear.Take() == "Buckler | +Amulet. Unidentified", "where the cursor goes by itself is said behind what is being said");
	ear.book.Pressed();
	ear.Read(By::Readout, Next, "Amulet");
	Check(ear.Take() == "Amulet", "after a key it is an answer again");
	ear.book.ByItself();
	ear.Land(Cell, false);
	ear.Read(By::Readout, Cell, "Buckler");
	Check(ear.Take() == "Buckler", "and so is where a key brings the cursor");
	ear.book.ByItself();
	ear.Read(By::Focus, Row, "YES");
	Check(ear.Take() == "YES", "another place is no part of it");
	// The death screen, 2026-12-30: a skill's key went down before "Continue" was named, and it cut off who the killer was.
	ear.Land(Other, false);
	ear.book.ByItself();
	ear.book.Pressed();
	ear.Read(By::Focus, Other, "Continue");
	Check(ear.Take() == "+Continue", "a key that brought the cursor nowhere makes no answer of a place not named yet");
	ear.book.ByItself();
	ear.book.Pressed();
	ear.book.Again(Other);
	ear.Read(By::Cursor, Other, "Continue");
	Check(ear.Take() == "Continue", "one that asks for the place does");
}
}

int main() {
	ByItself();
	NameThenLanding();
	Asked();
	Twice();
	Headings();
	OneLine();
	Values();
	Service();
	Words();
	Passed();
}
