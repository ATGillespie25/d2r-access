#include "async_log.h"
#include "cursor_voice.h"
#include "screen_reader.h"
#include "test_support.h"

#include <string>
#include <utility>
#include <vector>

namespace {
using namespace D2RAccess;
std::vector<std::string> speech;
constexpr PlaceSpeech::Place Row{1, 2}, Tab{1, 3};
auto& book = PlaceSpeech::Shared();
std::string called; // what the place is called now
int asked = 0;
void Read(const PlaceSpeech::Place& place, const char* words) {
	const auto line = book.Name(PlaceSpeech::By::Readout, place, words, true);
	if (!line.text.empty()) speech.push_back(line.text);
}
std::string Heard() {
	std::string all;
	for (const auto& line : speech) all += (all.empty() ? "" : " | ") + line;
	speech.clear();
	return all;
}
uint64_t now = 1000, pace = 40; // ms between updates
void Tick(const PlaceSpeech::Place& place) { CursorVoice::Tick(nullptr, now += pace, place, [] { ++asked; return called; }); }
// An update in which the readers looked, and one in which they were not due.
void Look(const PlaceSpeech::Place& place, int times = 1) { while (times--) { CursorVoice::Looked(); Tick(place); } }
void Owing(const PlaceSpeech::Place& place, int times = 1) { while (times--) { CursorVoice::Waits(); Tick(place); } }
}
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { speech.emplace_back(text); } }
namespace D2RAccess::AsyncLog {
void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void Warn(const D2RL::PluginContext*, const char*) noexcept {}
}

int main() {
	using namespace CursorVoice;
	called = "Sturdy Buckler";
	book.Landed(Row, false);
	Expect();
	for (int i = 0; i < 100; ++i) Tick(Row);
	Check(speech.empty(), "however long it takes, a place is not named before a reader has looked at it");
	Look(Row);
	Check(speech.empty() && !asked, "what the pointer came to is drawn with the next frame");
	speech.push_back("Third was slain"); // news says nothing of the place
	Look(Row);
	Check(Heard() == "Third was slain | Sturdy Buckler" && Said() == "Sturdy Buckler", "a second look with no words, and the cursor names it, whatever else was said");
	Look(Row, 50);
	Read(Row, "Sturdy Buckler. Row 2, column 1");
	Check(Heard() == "Row 2, column 1", "once, and a reader that comes late adds only the rest");

	Forget();
	book.Landed(Row, false);
	Expect();
	Read(Row, "Magic, Sturdy Buckler");
	Look(Row, 20);
	Check(Heard() == "Magic, Sturdy Buckler" && Said().empty() && !Expects(), "a place a reader named is left to it");
	Read(Row, "Row 2, column 1");
	speech.clear();
	Settled();
	Look(Row, 20);
	Check(speech.empty(), "nothing is waited for once it is settled");

	// A quest whose pane the game has yet to fill, or an item without its tooltip: "Empty" before "Den of Evil" (2026-12-30).
	Forget();
	book.Landed(Row, false);
	Expect();
	called = "Empty";
	Owing(Row, 4);
	Check(speech.empty(), "nothing is said for a reader that knows the game still owes it the words");
	Read(Row, "Den of Evil");
	Owing(Row);
	Check(Heard() == "Den of Evil", "and it says them");
	book.Landed(Row, false);
	Expect();
	int looks = 0;
	while (speech.empty() && looks < 100) { Owing(Row); ++looks; if (looks == 3) called = "Javelin"; }
	Check(Heard() == "Javelin" && looks == 15, "words that never come are not waited for for ever, and what is said is what it is called by then");

	// The end of that wait asks for updates and for time.
	for (const auto& [ms, most] : {std::pair{7, 73}, {17, 31}, {33, 17}, {142, 15}}) {
		pace = ms;
		called = "Javelin";
		book.Landed(Row, false);
		Expect();
		for (looks = 0; speech.empty() && looks < 200; ++looks) Owing(Row);
		Check(Heard() == "Javelin" && looks == most, "with " + std::to_string(ms) + " ms between updates it ends after " + std::to_string(looks));
	}
	pace = 40;

	Forget();
	book.Landed(Row, false);
	Expect();
	Owing(Row, 14);
	Hold();
	Owing(Row, 14);
	Check(speech.empty(), "with an answer to come first the looks are counted anew");
	Owing(Row);
	Check(Heard() == "Javelin", "and then it is named");
	book.Landed(Row, false);
	Expect();
	called.clear();
	Look(Row, 20);
	Check(speech.empty() && !Expects(), "what has no words is not called anything");
	Forget();

	// The list's name goes with the place, and by itself only when the place was named first.
	called = "Head. Empty";
	book.Landed(Row, false);
	book.Owe("Equipment");
	Expect();
	Look(Row, 2);
	Check(Heard() == "Equipment. Head. Empty", "the list and the place are one line");
	Read(Row, "Shared. Ring");
	book.Landed(Row, true);
	book.Owe("Stash");
	speech.clear();
	Look(Row);
	Check(Heard() == "Stash", "a list is not lost when its place had been named");
	Forget();

	// The skill tree's reader says the branch with the points left.
	Check(!ExpectsTab(), "no tab is waited for");
	ExpectTab("Poison and Bone");
	Check(ExpectsTab(), "one turned to is");
	book.Under("Poison and Bone");
	Look(Tab);
	Check(speech.empty() && !ExpectsTab(), "a tab its reader has named is left to it, and waited for no longer");
	ExpectTab("Curses");
	Look(Tab, 14);
	Check(speech.empty(), "nothing tells when the branch has turned");
	Look(Tab);
	Check(Heard() == "Curses" && Said() == "Curses" && !ExpectsTab(), "one it has not is named, so that is no wait for ever either");
	Passed();
}
