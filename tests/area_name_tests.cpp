#include "area_name.h"
#include "test_support.h"

using D2RAccess::AreaName::Names;

int main() {
	Names names;
	Check(names.Entered("Blood Moor") == "Blood Moor" && names.Last() == "Blood Moor", "the name is said as the level changes");
	Check(names.Banner("Entering The Blood Moor", "", false).empty(), "its banner tells nothing new");
	names.BannerGone();
	Check(names.Banner("Entering The Blood Moor", "Terrorized", false).empty(), "nor does one shown again where the player still is");
	names.BannerGone();

	Check(names.Entered("Cold Plains") == "Cold Plains" && names.Banner("Entering The Cold Plains", "Terrorized", false) == "Terrorized",
		"what stands under the name is said after it");
	Check(names.Last() == "Cold Plains. Terrorized", "and asked for again it is both");
	names.BannerGone();
	(void)names.Entered("Stony Field");
	Check(names.Banner("Entering The Stony Field", "Terrorized", true) == "Stony Field. Terrorized", "a name not said yet is said with it");
	names.BannerGone();
	(void)names.Entered("Dark Wood");
	Check(names.Banner("Entering The Dark Wood", "", true) == "Dark Wood", "or alone");
	names.BannerGone();

	// No banner ever comes: the name was said, and the next level is no different.
	Check(names.Entered("Den of Evil") == "Den of Evil" && names.Entered("Blood Moor") == "Blood Moor", "without a banner every area is named");
	(void)names.Banner("Entering The Blood Moor", "", false);
	names.BannerGone();

	// The name can't be read.
	Check(names.Entered("").empty() && names.Banner("Entering The Black Marsh", "", false) == "Entering The Black Marsh", "then the banner is said as it is");
	Check(names.Last() == "Entering The Black Marsh", "and repeated so");
	names.BannerGone();

	// The banner is there before the change of level is told.
	Check(names.Banner("Entering The Tamoe Highland", "Terrorized", false).empty(), "a banner that is early waits for the level");
	Check(names.Entered("Tamoe Highland") == "Tamoe Highland. Terrorized", "and is said with its name");
	names.BannerGone();
	(void)names.Banner("Entering The Tamoe Highland", "Terrorized", false);
	names.BannerGone();
	Check(names.Entered("Monastery Gate") == "Monastery Gate", "one that has gone is of no area come into later");
	names.Reset();
	Check(names.Last().empty(), "another game forgets it");
	Passed();
}
