#include "vitals_text.h"
#include "entity_model.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess;
using VitalsText::Companion;

namespace {
const auto& English = Strings::For(Strings::Language::enUS);
std::string Named(const char* format, const std::string& name) {
	std::string text(format);
	return text.replace(text.find("%s"), 2, name);
}

void Alerts() {
	const auto life = [](int fell, int now) { return VitalsText::Fallen(English.vitalsLife, Vitals::LifeSteps, fell, now); };
	Check(life(23, 23) == "Life 23", "two words");
	Check(life(23, 12) == "Life 12", "what it is now, not what it was");
	Check(life(23, 40).empty() && life(23, 25) == "Life 25", "nothing once it is over the step it fell through");
	Check(life(23, -1).empty(), "nor when it can't be read");
	Check(VitalsText::Fallen(English.vitalsMana, {}, 40, 60) == "Mana 60", "with every step said, both ways");
}

void Asked() {
	Check(VitalsText::Asked(English.vitalsLife, {47, 203}, English) == "Life 23, 47 of 203", "asked, the share comes first and the points after");
	Check(VitalsText::Asked(English.vitalsMana, {0, 40}, English) == "Mana 0, 0 of 40", "an empty orb is still an answer");
}

void Companions() {
	EntityModel::SetYards(true);
	const CollisionWorld::Position below{0, 30}; // world Y increasing is the down arrow's way
	Check(VitalsText::Say({.name = "Raine", .offset = below, .life = 40}, English) == "Raine, down, 20. Life 40", "name, direction, number, then life");
	Check(VitalsText::Say({.name = "Raine", .area = "Lut Gholein", .life = 40}, English) == "Raine, in Lut Gholein. Life 40", "in another area, its name");
	Check(VitalsText::Say({.name = "Raine", .offset = below, .life = 0}, English) == Named(English.targetDead, "Raine") + ", down, 20",
		"a dead friend is said to be dead before where they lie");
	Check(VitalsText::Say({.name = "Mercenary", .life = 62, .level = "Level 12"}, English) == "Mercenary. Life 62. Level 12", "nobody placed is given no place");
	Check(VitalsText::Say({.name = "Oak Sage"}, English) == "Oak Sage", "nothing known but the name");
	Check(VitalsText::Say({.name = "Oak Sage", .offset = CollisionWorld::Position{}, .life = 35}, English) == "Oak Sage, here. Life 35", "underfoot has no direction");
}
}

int main() {
	Alerts(); Asked(); Companions();
	Passed();
}
