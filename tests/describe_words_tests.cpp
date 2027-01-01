#include "describe_words.h"
#include "test_support.h"

using namespace D2RAccess;
using DescribeWords::Thing;
using EntityModel::Kind;

namespace {
const Strings::Table& English() { return Strings::For(Strings::Language::enUS); }
std::string Said(const Thing& thing) { return DescribeWords::Say(thing, English()); }
std::string Life(int percent) { return Said({.kind = Kind::Enemy, .name = "Fallen", .life = percent}); }

void Enemies() {
	Check(Life(100) == "Fallen. Unhurt" && Life(99) == "Fallen. Over half" && Life(51) == "Fallen. Over half", "unhurt and over half");
	Check(Life(50) == "Fallen. Under half" && Life(20) == "Fallen. Under half" && Life(19) == "Fallen. Nearly dead" && Life(1) == "Fallen. Nearly dead",
		"under half and nearly dead");
	Check(Said({.kind = Kind::Enemy, .name = "Fallen"}) == "Fallen. Nothing more", "a life that was not read is left out");
	Check(Life(0) == "Fallen. Nothing more", "and none is never said as a band");
	Check(Said({.kind = Kind::Enemy, .name = "Unique, Bishibosh", .life = 80, .nature = "Demon", .traits = "Fire Enchanted, Immune to Fire"})
		== "Unique, Bishibosh. Over half. Demon. Fire Enchanted, Immune to Fire", "life, nature, enchantments and immunities, and no place");
	Check(Said({.kind = Kind::Enemy, .name = "Andariel", .life = 48, .boss = true, .nature = "Demon"}) == "Andariel, 48 percent. Demon", "a boss's is a percentage");
	Check(Said({.kind = Kind::Enemy, .name = "Andariel", .life = 100, .boss = true}) == "Andariel, 100 percent", "and that alone is something");
	Check(Said({.kind = Kind::Enemy, .name = "Andariel", .boss = true}) == "Andariel. Nothing more", "unknown too");
}

void Others() {
	Check(Said({.kind = Kind::Player, .name = "Raine", .life = 40, .area = "Lut Gholein"}) == "Raine. Life 40, in Lut Gholein", "a player's life and area");
	Check(Said({.kind = Kind::Player, .name = "Raine", .area = "Lut Gholein"}) == "Raine, in Lut Gholein", "the area alone");
	Check(Said({.kind = Kind::Player, .name = "Raine"}) == "Raine. Nothing more", "one outside the party, beside us");
	Check(Said({.kind = Kind::Exit, .name = "Den of Evil", .leads = "Den of Evil"}) == "Den of Evil. Nothing more", "where it leads is not said twice");
	Check(Said({.kind = Kind::Exit, .name = "Portal", .leads = "Rogue Encampment"}) == "Portal. Rogue Encampment", "and is said when the name lacks it");
	Check(Said({.kind = Kind::Exit, .name = "Den of Evil", .unexplored = true, .leads = "Den of Evil"}) == "Den of Evil, unexplored", "a way never taken");
	Check(Said({.kind = Kind::Object, .name = "Teleport Pad", .detail = "Leads somewhere new"}) == "Teleport Pad. Leads somewhere new", "a pad");
	Check(Said({.kind = Kind::Object, .name = "Seal 3", .seals = "Seals left: 2"}) == "Seal 3. Seals left: 2", "a seal");
	Check(Said({.kind = Kind::Npc, .name = "Akara", .quest = true}) == "Akara. Quest", "a townsperson with something for us");
	for (const auto kind : {Kind::Npc, Kind::Object, Kind::Item, Kind::Room, Kind::Corpse})
		Check(Said({.kind = kind, .name = "Thing"}) == "Thing. Nothing more", "a thing with nothing to add");
}

void Skills() {
	Check(DescribeWords::Skill("Fire Bolt", "creates a magical flaming missile", English()) == "Fire Bolt. creates a magical flaming missile", "the skill's own sentence");
	Check(DescribeWords::Skill("Loot", std::nullopt, English()) == "Loot. Nothing more" && DescribeWords::Skill("Loot", "", English()) == "Loot. Nothing more", "none");
}
}

int main() {
	Enemies();
	Others();
	Skills();
	Passed();
}
