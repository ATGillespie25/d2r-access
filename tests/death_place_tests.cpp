#include "death_place.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::DeathPlace;
using EntityModel::Category;
using EntityModel::Entity;
using EntityModel::Kind;

namespace {

Entity Exit(uint32_t id, int destination, double x, double y) {
	return {id, Kind::Exit, {x, y}, "to " + std::to_string(destination), id, false, Category::Exit, static_cast<uint32_t>(destination)};
}
Entity Waypoint(uint32_t id, double x, double y) {
	return {id, Kind::Object, {x, y}, "waypoint", id, false, Category::Waypoint};
}

constexpr bool Alive = true, Down = false;

void PlaceGoesWithItsCorpse() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, Alive);
	memory.Died({7, 8, {300, 400}});
	Check(!memory.Find(7), "a death with no corpse yet offers no place");
	// Nobody pressed Escape for as long as it took.
	for (int look = 0; look < 10000; ++look) memory.Observe({}, Down);
	Check(!memory.Find(7), "nor does it however long it is looked for");
	memory.Observe({5}, Alive);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "the corpse that appears after a death ties its place");
	Check(memory.Observe({5}, Alive) == 0 && memory.Find(7), "the place stays for as long as the corpse lies there");
	Check(!memory.Find(9), "another map has no place");
	Check(memory.Observe({}, Alive) == 1 && !memory.Find(7), "the place goes once the corpse is taken");
}

void CorpseMayComeBeforeTheDeathScreen() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({3}, Alive);
	memory.Observe({3, 5}, Down);
	memory.Died({7, 8, {300, 400}});
	Check(memory.Find(7) != nullptr, "a corpse listed while the player lay dead, before the death screen, is that death's");
	memory.Observe({5}, Alive);
	Check(memory.Find(7) != nullptr, "taking an older corpse leaves the place");
	memory.Observe({}, Alive);
	Check(!memory.Find(7), "taking its own corpse ends it");
}

void CorpseMovedToTownIsNoPlace() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, Alive);
	memory.Died({7, 8, {300, 400}});
	memory.Observe({5}, Alive);
	memory.Enter(2);
	Check(!memory.Find(7), "a new game has moved the corpse to town");
	memory.Observe({}, Alive);
	memory.Observe({5}, Alive); // the one in town, listed a moment after joining
	memory.Died({7, 9, {1, 1}});
	Check(!memory.Find(7), "the corpse in town is not taken for a death's that comes right after");
	memory.Observe({5, 6}, Down);
	Check(memory.Find(7) && memory.Find(7)->level == 9, "the later death's own corpse is");
}

void DeathWithNothingWornKeepsTheFormerPlace() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, Alive);
	memory.Died({7, 8, {300, 400}});
	memory.Observe({5}, Alive);
	memory.Died({7, 2, {10, 10}});
	memory.Observe({5}, Alive);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "a death that left no corpse doesn't hide where one lies");
	memory.Died({7, 3, {20, 20}});
	memory.Observe({5, 9}, Alive);
	Check(memory.Find(7)->level == 3, "the next corpse is the next death's, and the latest place comes first");
	memory.Observe({5}, Alive);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "and the former one is back when that corpse is taken");
}

void CorpseListedAgainIsNotNew() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({5}, Alive);
	memory.Died({7, 2, {10, 10}}); // with nothing worn
	memory.Observe({}, Alive);
	memory.Observe({5}, Alive);
	Check(!memory.Find(7), "one the roster leaves out and lists again is no new corpse");
}

void StepFollowsKnownExits() {
	// Lut Gholein (40) -> Sewers 1 (47) -> Sewers 2 (48) -> Sewers 3 (49).
	KnownPlaces known{
		{40, {Exit(1, 47, 100, 100), Exit(2, 47, 20, 20), Exit(3, 41, 10, 10)}},
		{41, {Exit(4, 40, 0, 0)}},
		{47, {Exit(5, 40, 0, 0), Exit(6, 48, 50, 50)}},
		{48, {Exit(7, 47, 0, 0), Exit(8, 49, 60, 60)}},
		{49, {Exit(9, 48, 0, 0)}},
	};
	auto step = NextStep(40, 49, known, {0, 0});
	Check(step && step->landmark.id == 2 && step->next == 47 && !step->waypoint,
		"the step is the nearest exit into the next level of the shortest known route");
	step = NextStep(48, 49, known, {0, 0});
	Check(step && step->landmark.id == 8 && step->next == 49, "one level away, the step is the exit into the death level");
	step = NextStep(41, 49, known, {0, 0});
	Check(step && step->landmark.id == 4 && step->next == 40, "a level off the route first leads back onto it");
	Check(!NextStep(49, 49, known, {0, 0}), "on the death level there is no step");
	Check(!NextStep(50, 49, known, {0, 0}), "a level with nothing known offers no step");
}

void WaypointOnlyWithoutAWalkingRoute() {
	KnownPlaces known{
		{40, {Waypoint(1, 5, 5), Exit(2, 41, 10, 10)}},
		{41, {Exit(3, 40, 0, 0)}},
		{47, {Waypoint(4, 0, 0), Exit(5, 48, 1, 1)}},
		{48, {Waypoint(6, 0, 0), Exit(7, 49, 1, 1)}},
		{49, {}},
	};
	auto step = NextStep(40, 49, known, {0, 0});
	Check(step && step->waypoint && step->landmark.id == 1 && step->next == 48,
		"with no walking route the waypoint leads to the known waypoint nearest the death level");
	known[49].push_back(Waypoint(8, 0, 0));
	step = NextStep(40, 49, known, {0, 0});
	Check(step && step->waypoint && step->next == 49, "a waypoint on the death level itself is picked first");
	known[40].push_back(Exit(9, 47, 50, 50));
	step = NextStep(40, 49, known, {0, 0});
	Check(step && !step->waypoint && step->landmark.id == 9, "a known walking route wins over the waypoint");
	known[40] = {Exit(2, 41, 10, 10)};
	known[47].push_back(Exit(10, 40, 0, 0));
	known[47].erase(known[47].begin() + 1);
	Check(!NextStep(40, 49, known, {0, 0}), "without a route or a waypoint here there is no step");
}

void TheWaySaysEachPlaceOnce() {
	const auto& strings = Strings::For(Strings::Language::enUS);
	Step step{Exit(1, 8, 0, 0), 8, false};
	const auto said = [&](const char* way, const char* next) { return StepName(step, way, next, strings); };
	Check(said("Blood Moor", "Blood Moor") == "where you died, Blood Moor", "the way out to take, not the area died in");
	step.waypoint = true;
	Check(said("Waypoint", "Dark Wood") == "where you died, Waypoint, Dark Wood", "a waypoint says which level to pick");
}

void DeathPlaceIsACorpseLandmark() {
	const auto entity = Landmark({7, 49, {12, 34}}, "where you died");
	Check(entity.kind == Kind::Corpse && entity.category == Category::Corpse && entity.placeId == Identity
		&& entity.position.x == 12 && entity.name == "where you died", "the death place is listed with the corpses, by its own identity");
}

}

int main() {
	PlaceGoesWithItsCorpse();
	CorpseMayComeBeforeTheDeathScreen();
	CorpseMovedToTownIsNoPlace();
	DeathWithNothingWornKeepsTheFormerPlace();
	CorpseListedAgainIsNotNew();
	StepFollowsKnownExits();
	WaypointOnlyWithoutAWalkingRoute();
	TheWaySaysEachPlaceOnce();
	DeathPlaceIsACorpseLandmark();
	Passed();
	return 0;
}
