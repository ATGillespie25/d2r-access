#include "async_log.h"
#include "cursor_voice.h"
#include "screen_reader.h"
#include "test_support.h"

#include <string>
#include <vector>

namespace {
using namespace D2RAccess;
std::vector<std::string> speech;
constexpr PlaceSpeech::Place Row{1, 2}, Tab{1, 3};
auto& book = PlaceSpeech::Shared();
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
}
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { speech.emplace_back(text); } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	using namespace CursorVoice;
	book.Landed(Row, false);
	Expect(1000, "Sturdy Buckler");
	Tick(nullptr, 1449, Row);
	Check(speech.empty(), "the readers have a moment for it");
	speech.push_back("Third was slain"); // news says nothing of the place
	Tick(nullptr, 1450, Row);
	Check(Heard() == "Third was slain | Sturdy Buckler" && Said() == "Sturdy Buckler", "and then the cursor names it, whatever else was said meanwhile");
	Tick(nullptr, 3000, Row);
	Read(Row, "Sturdy Buckler. Row 2, column 1");
	Check(Heard() == "Row 2, column 1", "once, and a reader that comes late adds only the rest");

	Forget();
	book.Landed(Row, false);
	Expect(4000, "Buckler");
	Read(Row, "Magic, Sturdy Buckler");
	Tick(nullptr, 4500, Row);
	Check(Heard() == "Magic, Sturdy Buckler" && Said().empty(), "a place a reader named is left to it");
	Read(Row, "Row 2, column 1");
	speech.clear();
	Settled();
	Tick(nullptr, 9000, Row);
	Check(speech.empty(), "nothing is waited for once it is settled");

	Forget();
	book.Landed(Row, false);
	Expect(20000, "Amulet");
	Hold(20440);
	Tick(nullptr, 20800, Row);
	Check(speech.empty(), "with an answer to come first the wait begins again");
	Tick(nullptr, 20890, Row);
	Check(Heard() == "Amulet", "and then it is named");
	Forget();

	// The skill tree's reader says the branch with the points left.
	Check(!ExpectsTab(), "no tab is waited for");
	ExpectTab(10000, "Poison and Bone");
	Check(ExpectsTab(), "one turned to is");
	book.Under("Poison and Bone");
	Tick(nullptr, 10500, Tab);
	Check(speech.empty() && !ExpectsTab(), "a tab its reader has named is left to it, and waited for no longer");
	ExpectTab(11000, "Curses");
	Tick(nullptr, 11500, Tab);
	Check(Heard() == "Curses" && Said() == "Curses" && !ExpectsTab(), "one it has not is named, so that is no wait for ever either");
	Passed();
}
