#include "said_once.h"
#include "test_support.h"

using namespace D2RAccess::SaidOnce;

int main() {
	Check(WithoutHeading("Hardcore\r\n\r\nIf a hardcore character dies", "Hardcore") == "If a hardcore character dies", "a tooltip loses the heading that repeats the name");
	Check(WithoutHeading("Hardcore characters die", "Hardcore") == "Hardcore characters die", "a sentence that begins with it stays whole");
	Check(WithoutHeading("Learn More", "Shop") == "Learn More" && WithoutHeading("Shop", "Shop").empty(), "another text stays, a mere repeat goes");
	Passed();
}
