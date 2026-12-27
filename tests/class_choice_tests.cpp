#include "class_choice.h"
#include "test_support.h"

using namespace D2RAccess::ClassChoice;

int main() {
	Check(Of(false, true, 50).word == Word::Wait, "the click is not taken yet");
	auto said = Of(true, true, 100);
	Check(said.word == Word::Chosen && said.interrupt, "said as the figure sets off, not when it arrives 3.6 seconds later");
	said = Of(true, false, 1700);
	Check(said.word == Word::Chosen && !said.interrupt, "with the cursor gone on it does not cut in");
	said = Of(false, false, LostMs);
	Check(said.word == Word::Lost && !said.interrupt, "nor does the news that the click was lost");
	Check(Of(false, true, LostMs).interrupt, "which answers the key where the cursor still is");
	Passed();
}
