#include "phrase.h"
#include "test_support.h"

using namespace D2RAccess;

namespace {
std::string Joined(std::string text, const std::string& part) {
	Phrase::Append(text, part);
	return text;
}
}

int main() {
	Check(Joined("", "Belt") == "Belt", "the first part stands alone");
	Check(Joined("Belt", "Empty") == "Belt. Empty", "parts are a sentence apart");
	Check(Joined("Belt.", "Empty") == "Belt. Empty", "a part that ends its own sentence gets no second full stop");
	Check(Joined("Belt", "") == "Belt", "an empty part adds nothing");
	Check(Joined("Belt", "Belt") == "Belt", "a part that is all that was said is not said again");
	Check(Joined("Stash. Belt", "Belt") == "Stash. Belt. Belt", "a part that is only the end of what was said is news");
	Check(Phrase::Formatted("Placed in %s", "Belt") == "Placed in Belt", "a format takes its text");
	Check(Phrase::Formatted("%s", std::string(400, 'a')).size() == 159, "a text too long for a phrase is cut, not dropped");
	Passed();
	return 0;
}
