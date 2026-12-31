#include "place_news.h"
#include "test_support.h"

using D2RAccess::EntityModel::Category;
using D2RAccess::PlaceNews::Arriving;
using D2RAccess::PlaceNews::Worth;

int main() {
	Check(!Worth(true, Category::Stash, false, true) && !Worth(true, Category::Waypoint, false, true) && !Worth(true, Category::Exit, false, true),
		"what a town has as the player arrives is no news");
	Check(!Worth(true, Category::Stash, false, false) && !Worth(true, Category::Waypoint, false, false), "nor are its stash and waypoint when they come into reach later");
	Check(Worth(true, Category::Exit, false, false), "a way out found while walking about a town is");
	Check(Worth(false, Category::Waypoint, false, true) && Worth(false, Category::Exit, false, true), "outside a town the map is new, so what lies beside the arrival is news");
	Check(Worth(true, Category::Quest, true, true), "a quest object is news anywhere");
	Check(Arriving({100, 100}, {100, 100}) && Arriving({100, 100}, {101, 101}), "the player has arrived for as long as they stand where they came in");
	Check(!Arriving({100, 100}, {104, 100}), "and not once they have walked off");
	Passed();
}
