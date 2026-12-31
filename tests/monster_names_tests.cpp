#include "monster_names.h"
#include "test_support.h"

#include <functional>
#include <map>
#include <string>

using namespace D2RAccess::MonsterNames;
namespace {
constexpr std::string_view Carver = "Trinchante. Demonio", Shaman = "Chamán trinchante. Demonio";

// What the world would answer, by name; without an entry it can't tell.
struct World {
	std::map<std::string, bool, std::less<>> enemies;
	std::optional<bool> operator()(std::string_view label) const {
		const auto known = enemies.find(label);
		return known == enemies.end() ? std::nullopt : std::optional(known->second);
	}
};

void Reach() {
	Gate gate;
	Check(!gate.Admit(Carver, 12.0, false, 3.0), "a monster beyond attack reach is not named");
	Check(gate.Admit(Carver, 2.5, false, 3.0), "it is named once it comes within reach");
	Check(gate.Admit(Carver, 2.5, false, 3.0), "and stays admitted while the plate keeps showing it");
	Gate elite;
	Check(elite.Admit("Rakanishu", 12.0, true, 3.0), "bosses and elites are named from first sight");
	Gate unknown;
	Check(unknown.Admit(Carver, std::nullopt, false, 3.0), "a label no unit carries keeps today's behaviour");
	Gate noReach;
	Check(noReach.Admit(Carver, 12.0, false, std::nullopt), "an unknown reach drops only the reach rule");
}

// The pattern of the 2026-09-29 log: the target traded every 160 ms to 1.1 s.
void Trading() {
	Gate gate;
	World world{{{std::string(Carver), true}, {std::string(Shaman), true}}};
	const auto admit = [&](std::string_view label) { gate.Look(world); return gate.Admit(label, 2.0, false, 15.0); };
	Check(admit(Carver), "the first name is spoken");
	Check(admit(Shaman), "a different name is spoken");
	for (int round = 0; round < 1000; ++round) Check(!admit(round % 2 ? Shaman : Carver), "names traded back and forth stay silent, however long");
	gate.Absent();
	Check(!admit(Carver), "and so they do with the plate empty between, while one of them is on screen");
	world.enemies[std::string(Carver)] = false;
	gate.Look(world);
	Check(!admit(Shaman), "one name's end is not the other's");
	world.enemies[std::string(Carver)] = true;
	Check(admit(Carver), "when all of the name were gone, the next one is named");
}

// The world can't be read, or knows the name otherwise than the plate: the empty plate is all there is to go by.
void Unknown() {
	Gate gate;
	const World blind;
	const auto admit = [&](std::string_view label) { gate.Look(blind); return gate.Admit(label, std::nullopt, false, 15.0); };
	Check(admit(Carver) && admit(Shaman) && !admit(Carver), "names that trade places stay silent");
	gate.Absent();
	Check(admit(Carver), "once the plate was empty they are news again");
	World late{{{std::string(Carver), false}}};
	gate.Look(late);
	Check(gate.Admit(Carver, 2.0, false, 15.0), "a name never seen on anybody is not taken for gone while the plate shows it");
}

void Interruptions() {
	Gate edge;
	const World world{{{std::string(Carver), true}}};
	Check(edge.Admit(Carver, 2.9, false, 3.0), "named at the edge");
	edge.Look(world);
	Check(!edge.Admit(Carver, 3.1, false, 3.0), "stepping out of reach silences it");
	Check(!edge.Admit(Carver, 2.9, false, 3.0), "and stepping back in does not repeat it");
	edge.Reset();
	Check(edge.Admit(Carver, 2.9, false, 3.0), "a reset forgets every name");
}

void Speech() {
	Check(Speakable("Chamán trinchante. Demonio \xE2\x80\xA2 Invoca trinchantes")
		== "Chamán trinchante. Demonio, Invoca trinchantes", "the affix dot is a pause");
	Check(Speakable("Ruptura. Demonio \xE2\x80\xA2 Extra fuerte \xE2\x80\xA2 Encantamiento de aura")
		== "Ruptura. Demonio, Extra fuerte, Encantamiento de aura", "every affix dot is a pause");
	Check(Speakable("\xE2\x80\xA2 Rápido") == "Rápido" && Speakable("Zombi \xE2\x80\xA2") == "Zombi",
		"leading and trailing dots vanish");
	Check(Speakable("Zombi. Muerto viviente") == "Zombi. Muerto viviente", "a plain label is unchanged");
}
}

int main() {
	Reach(); Trading(); Unknown(); Interruptions(); Speech();
	Passed();
}
