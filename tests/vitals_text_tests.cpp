#include "vitals_text.h"
#include "entity_radar.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess;
using VitalsText::Companion;

namespace {
const auto& English = Strings::For(Strings::Language::enUS);
std::string Fallen(const Vitals::Alert& alert, const Vitals::MercenaryMeter::Alert& mercenary = {}, const std::string& name = "Mercenary",
	std::string_view level = {}) {
	return VitalsText::Fallen(alert, mercenary, name, level, English);
}
std::string Named(const char* format, const std::string& name) {
	std::string text(format);
	return text.replace(text.find("%s"), 2, name);
}

void Alerts() {
	Check(Fallen({}).empty(), "nothing fell, nothing said");
	Check(Fallen({.life = 23}) == "Life 23", "danger is two words");
	Check(Fallen({.life = 23, .mana = 18}, {.life = 22}) == "Life 23. Mana 18. Mercenary 22", "the player's own life comes first");
	Check(Fallen({}, {.life = 0}) == Named(English.targetDead, "Mercenary"), "a dead mercenary is dead, not at nothing");
	Check(Fallen({}, {.life = 0}, {}) == "Mercenary 0", "without the game's word for it, the number still tells");
	Check(Fallen({}, {.level = 12}, {}, "Mercenary. Level 12") == "Mercenary. Level 12", "a level gained stands alone");
	Check(Fallen({}, {.level = 12}, {}, {}).empty(), "a level whose words could not be read is not half said");
}

void Asked() {
	Check(VitalsText::Asked(English.vitalsLife, {47, 203}, English) == "Life 23, 47 of 203", "asked, the share comes first and the points after");
	Check(VitalsText::Asked(English.vitalsMana, {0, 40}, English) == "Mana 0, 0 of 40", "an empty orb is still an answer");
}

void Companions() {
	EntityRadar::SetYards(true);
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
