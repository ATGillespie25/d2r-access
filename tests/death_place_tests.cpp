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

void PlaceGoesWithItsCorpse() {
	constexpr uint64_t Limit = Memory::ClaimMs;
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, 1000);
	memory.Died({7, 8, {300, 400}}, 2000);
	Check(!memory.Find(7), "a death with no corpse yet offers no place");
	memory.Observe({5}, 2100);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "the corpse that appears after a death ties its place");
	Check(memory.Observe({5}, 2000 + 10 * Limit) == 0 && memory.Find(7), "the place stays for as long as the corpse lies there");
	Check(!memory.Find(9), "another map has no place");
	Check(memory.Observe({}, 90000) == 1 && !memory.Find(7), "the place goes once the corpse is taken");
}

void CorpseMayComeBeforeTheDeathScreen() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({3}, 1000);
	memory.Observe({3, 5}, 2000);
	memory.Died({7, 8, {300, 400}}, 2100);
	Check(memory.Find(7) != nullptr, "a corpse listed just before the death screen is that death's");
	memory.Observe({5}, 3000);
	Check(memory.Find(7) != nullptr, "taking an older corpse leaves the place");
	memory.Observe({}, 4000);
	Check(!memory.Find(7), "taking its own corpse ends it");
}

void CorpseMovedToTownIsNoPlace() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, 1000);
	memory.Died({7, 8, {300, 400}}, 2000);
	memory.Observe({5}, 2100);
	memory.Enter(2);
	Check(!memory.Find(7), "a new game has moved the corpse to town");
	memory.Observe({}, 5000);
	memory.Observe({5}, 5100); // the one in town, listed a moment after joining
	memory.Died({7, 9, {1, 1}}, 5100 + Memory::ClaimMs + 1);
	Check(!memory.Find(7), "the corpse in town is not taken for a later death's");
	memory.Observe({5, 6}, 11000);
	Check(memory.Find(7) && memory.Find(7)->level == 9, "the later death's own corpse is");
}

void DeathWithNothingWornKeepsTheFormerPlace() {
	Memory memory;
	memory.Enter(1);
	memory.Observe({}, 1000);
	memory.Died({7, 8, {300, 400}}, 2000);
	memory.Observe({5}, 2100);
	memory.Died({7, 2, {10, 10}}, 60000);
	memory.Observe({5}, 60100);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "a death that left no corpse doesn't hide where one lies");
	memory.Observe({5}, 60100 + Memory::ClaimMs);
	memory.Observe({5, 9}, 200000);
	Check(memory.Find(7)->level == 8, "a corpse much later is not that death's");
	memory.Died({7, 3, {20, 20}}, 200001);
	Check(memory.Find(7)->level == 3, "the latest place comes first");
	memory.Observe({5}, 210000);
	Check(memory.Find(7) && memory.Find(7)->level == 8, "and the former one is back when that corpse is taken");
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
	step.landmark.name = "To The Den of Evil";
	const auto said = [&](const char* next = "") { return StepName(step, 8, "Den of Evil", next, strings); };
	Check(said() == "way to where you died, Den of Evil", "an exit straight into the level died on names it once");
	step.landmark.name = "Blood Moor";
	step.next = 2;
	Check(said() == "way to where you died, Den of Evil: Blood Moor", "one level further off, the exit to take is said too");
	step.landmark.name = "Waypoint";
	step.waypoint = true;
	Check(said("Cold Plains") == "way to where you died, Den of Evil: Waypoint, choose Cold Plains", "a waypoint says which level to pick");
	step.next = 8;
	Check(said("Den of Evil") == "way to where you died, Waypoint, choose Den of Evil", "and names the level died on once when that is the one");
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
	StepFollowsKnownExits();
	WaypointOnlyWithoutAWalkingRoute();
	TheWaySaysEachPlaceOnce();
	DeathPlaceIsACorpseLandmark();
	Passed();
	return 0;
}
