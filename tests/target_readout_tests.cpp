#include "spoken_direction.h"
#include "target_readout.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess;
using EntityRadar::Category;
using EntityRadar::Entity;
using EntityRadar::Kind;

namespace {
const Strings::Table& English = Strings::For(Strings::Language::enUS);

Entity Exit(const char* name, Category category = Category::Exit) {
	Entity entity;
	entity.kind = Kind::Exit;
	entity.category = category;
	entity.name = name;
	entity.destinationLevel = 8;
	return entity;
}
std::string Name(const Entity& entity, const char* destination = "") { return TargetReadout::Name(entity, destination, English); }

void DirectionThenNumber() {
	Check(EntityRadar::Yards(), "distances start in yards");
	// Up walks toward falling Y, right toward rising X.
	Check(TargetReadout::Say("Fallen", {6, -6}, 6, English) == "Fallen, up right, 4", "name, direction, bare yards");
	Check(TargetReadout::Say("Chest", {-18, 0}, 18, English) == "Chest, left, 12", "a single arrow");
	Check(TargetReadout::Say("Chest", {1, 0}, 1, English) == "Chest, here", "underfoot has no direction");
	EntityRadar::SetYards(false);
	Check(TargetReadout::Say("Chest", {-18, 0}, 18, English) == "Chest, left, 18 units", "a number that is not yards says what it is");
	EntityRadar::SetYards(true);
	SpokenDirection::SetStyle(SpokenDirection::Style::Compass);
	Check(TargetReadout::Say("Chest", {-18, 0}, 18, English) == std::string("Chest, ") + English.compassPoints[6] + ", 12", "the chosen kind of direction");
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
}

void WaysOut() {
	Check(Name(Exit("To The Den of Evil"), "Den of Evil") == "Den of Evil", "a way out is called after where it leads");
	Check(Name(Exit("Stairs")) == "Stairs", "or by its own name when that is not known");
	Check(Name(Exit("Tower Cellar", Category::Quest), "Tower Cellar Level 1") == "Tower Cellar Level 1", "a quest's way too");
	auto portal = Exit("Raine's portal", Category::Portal);
	portal.owner = "Raine";
	Check(Name(portal, "Rogue Encampment") == "Raine's portal", "a player's portal keeps its owner");
	auto tomb = Exit("To Tal Rasha's Tomb: circle");
	tomb.worldName = "To Tal Rasha's Tomb";
	Check(Name(tomb, "Tal Rasha's Tomb") == "To Tal Rasha's Tomb: circle", "the seven tombs keep the mark that tells them apart");
	Check(Name(Exit("where you died, by the stairs", Category::Corpse), "Den of Evil") == "where you died, by the stairs", "the way to a death place keeps its words");
	Check(Name(Exit("unexplored area 9, through Black Marsh", Category::UnexploredRoom), "Black Marsh") == "unexplored area 9, through Black Marsh",
		"and so does the way round to unexplored ground");
}

// Whether `name` ends in a direction's words: what follows the comma would then sound like more of it.
bool EndsInDirection(const std::string& name, const Strings::Table& strings) {
	for (const char* word : strings.arrowWords)
		if (name == word || name.ends_with(std::string(" ") + word)) return true;
	return false;
}
void NoPlaceNameEndsInADirection() {
	for (size_t i = 0; i < Strings::LanguageCount; ++i) {
		const auto language = static_cast<Strings::Language>(i);
		const auto& strings = Strings::For(language);
		for (const char* place : strings.placeFeatures)
			Check(!EndsInDirection(place, strings), std::string(Strings::LocaleCode(language)) + ": \"" + place + "\" does not end like a direction");
	}
}

void Others() {
	Entity room;
	room.kind = Kind::Room;
	room.category = Category::UnexploredRoom;
	room.name = "unexplored area 47";
	Check(Name(room) == "Unexplored", "a room's number is the mod's own and is not said");
	Entity boss;
	boss.kind = Kind::Enemy;
	boss.name = "Bishibosh";
	boss.enemy.plate = "unique";
	Check(Name(boss) == "Bishibosh, unique", "an enemy's rank stays with its name");
}
}

int main() {
	DirectionThenNumber();
	WaysOut();
	NoPlaceNameEndsInADirection();
	Others();
	Passed();
}
