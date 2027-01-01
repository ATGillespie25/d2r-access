#include "jump_service.h"

#include "combat_target.h"
#include "ground_items.h"
#include "kill_notice.h"
#include "known_ground_service.h"
#include "level_fixture.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "movement_service.h"
#include "native_pets.h"
#include "play_scene.h"
#include "room_graph.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "terrain_service.h"
#include "test_support.h"

#include <windows.h>
#include <algorithm>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

// H over a level in memory: which unexplored place it names, before and after a walk was refused.
using namespace D2RAccess;
using namespace LevelFixture;
using Jump::Kind;
using KnownGround::Ids;
using MapSurvey::Landmark;

namespace {
const std::vector<NativeRooms::Room> levelRooms = Level{}.Rooms();
const RoomGraph::Graph graph = RoomGraph::Build(levelRooms);
const CollisionWorld::Position Start{Left + RoomCells / 2.0, Top + RoomCells / 2.0};
Play::Lifecycle play{true, 42, 1, 0, 2, 0, 0};
std::vector<Landmark> listed;
std::optional<Ids> enterable; // nothing: walks are not limited
CurrentTarget::Holder held;
std::string said;
std::vector<CombatTarget::Candidate> monsters; // on screen, nearest first
CollisionWorld::Position standing = Start;

const NativeRooms::Room& RoomAt(int column, int row) { return levelRooms[static_cast<size_t>(row) * Across + column]; }
std::string NameOf(int column, int row) { return std::to_string(column) + "," + std::to_string(row); }
Landmark Place(int column, int row) {
	const auto bounds = NativeRooms::Subtiles(RoomAt(column, row));
	Landmark place;
	place.entity.kind = EntityModel::Kind::Room;
	place.entity.category = EntityModel::Category::UnexploredRoom;
	place.entity.placeId = RoomAt(column, row).id;
	place.entity.id = static_cast<uint32_t>(row * Across + column + 1);
	place.entity.position = {(bounds.minX + bounds.maxX) / 2.0, (bounds.minY + bounds.maxY) / 2.0};
	place.entity.name = NameOf(column, row);
	return place;
}
std::string Press(int delta = 1) {
	said.clear();
	Sleep(20); // a press later than the last, by the clock the target goes by
	(void)JumpService::Step(play, Kind::Unexplored, delta);
	return said;
}
void Begin(std::initializer_list<Landmark> places) {
	JumpService::Reset();
	held.Clear();
	enterable.reset();
	listed = places;
}
}

namespace D2RAccess::Play {
bool Look(const Lifecycle& state, Scene& scene, bool, bool, const std::optional<Errand>&) {
	scene.world = Level{}.Loaded(Start, Down);
	scene.world.session = state.session;
	scene.world.level = state.level;
	scene.grid = Navigation::Build(scene.world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
	return scene.read = true;
}
std::vector<CombatTarget::Candidate> Monsters(const Scene&) { return monsters; }
}
namespace D2RAccess::LevelMemory {
const RoomGraph::Graph* Rooms(const Lifecycle&) { return &graph; }
const LevelRoute::Reach* Reached(const Lifecycle&, const CollisionWorld::World&) { return nullptr; }
}
namespace D2RAccess::KnownGroundService {
std::optional<Ids> Enterable(const Play::Lifecycle&, const CollisionWorld::World&) { return enterable; }
}
namespace D2RAccess::TerrainService {
std::vector<NativeRooms::Room> ExploredRooms(int, const std::vector<NativeRooms::Room>&, CollisionWorld::Position) { return {RoomAt(0, 0)}; }
}
namespace D2RAccess::MovementService {
const std::vector<uint64_t>& GivenUp() { static const std::vector<uint64_t> none; return none; }
}
namespace D2RAccess::NativePets { std::optional<CollisionWorld::Position> PositionOf(uint32_t, uint32_t) { return standing; } }
namespace D2RAccess::GroundItems::LootFilter { bool Active() { return false; } }
namespace D2RAccess::MapSurveyService {
bool Known(std::vector<Landmark>& landmarks) { landmarks = listed; return true; }
std::string ChooseAndSay(const Landmark& landmark, CurrentTarget::Source source, const std::string&) {
	held.Choose(landmark.entity, source, GetTickCount64());
	return said = landmark.entity.name;
}
}
namespace D2RAccess::TargetService { CurrentTarget::Holder& Held() { return held; } }
namespace D2RAccess::KillNotice { void SayNone() { said = Strings::Current().targetNone; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { said = text; } }

namespace {
void Order() {
	Begin({Place(1, 0), Place(0, 1), Place(2, 0), Place(3, 0)});
	Check(Press() == "1,0" && Press() == "0,1" && Press() == "2,0" && Press() == "3,0", "with no limit on walks H goes by how many rooms away");
	Begin({Place(1, 0), Place(0, 1), Place(2, 0), Place(3, 0)});
	enterable = Ids{RoomAt(0, 1).id, RoomAt(3, 0).id};
	Check(Press() == "0,1" && Press() == "3,0", "places to be entered now come first, in that order");
	Check(Press() == "1,0" && Press() == "2,0", "and the rest after them: none is left out");
	std::vector<Landmark> places;
	Ids enter;
	Check(JumpService::Unexplored(play, places, enter) && places.size() == 4 && places[0].entity.name == "0,1" && enter == *enterable,
		"the hint chooses from the same list, and what can be entered of it");
}

void Suggestion() {
	const auto places = {Place(1, 0), Place(0, 1), Place(2, 0), Place(3, 0)};
	const auto refuse = [&] {
		Begin(places);
		held.Choose(Place(4, 4).entity, CurrentTarget::Source::Pick, GetTickCount64()); // what the walk was to
		JumpService::Suggest(play, RoomAt(2, 0).id);
	};
	refuse();
	Check(Press() == "2,0", "after a refused walk H names the place it was sent to first");
	Check(Press() == "1,0" && Press() == "0,1" && Press() == "3,0", "then goes on in the usual order, without saying it again");
	refuse();
	Check(Press(-1) == "2,0", "either way round");
	refuse();
	(void)JumpService::Nearest(play, Kind::Unexplored);
	Check(said == "1,0" && Press() == "0,1", "the nearest is the nearest, and the suggestion is over");
	refuse();
	Sleep(20);
	held.Choose(Place(3, 3).entity, CurrentTarget::Source::Pick, GetTickCount64());
	Check(Press() == "1,0", "another choice since drops it");
	refuse();
	++play.level;
	Check(Press() == "1,0", "so does another level");
	refuse();
	JumpService::Suggest(play, 12345);
	Check(Press() == "1,0", "a place no longer listed is passed over");
}
}

namespace {
// Tab after S has said whom to cut through.
void Offers() {
	const auto enemy = [](uint32_t id, const char* name, double away) {
		CombatTarget::Candidate monster;
		monster.entity.kind = EntityModel::Kind::Enemy;
		monster.entity.unit = 1;
		monster.entity.id = id;
		monster.entity.name = name;
		monster.entity.position = {Start.x + away, Start.y};
		monster.distance = away;
		return monster;
	};
	const auto tab = [](int delta = 1) {
		said.clear();
		Sleep(20);
		(void)JumpService::Step(play, Kind::Enemy, delta);
		return said;
	};
	const auto offer = [&](uint32_t id = 3) {
		JumpService::Reset();
		held.Clear();
		standing = Start;
		monsters = {enemy(1, "Fallen", 4), enemy(2, "Quill Rat", 6), enemy(3, "Brute", 8)};
		JumpService::Offer(play, id, Start);
	};
	offer();
	Check(tab() == "Brute", "Tab names the enemy S said first");
	Check(tab() == "Fallen" && tab() == "Quill Rat", "once, then goes on from the nearest not yet heard");
	offer();
	held.Choose(monsters[2].entity, CurrentTarget::Source::Step, GetTickCount64());
	JumpService::Offer(play, 3, Start);
	Check(tab() == "Brute", "it names it again when it is the target already");
	offer();
	Check(tab(-1) != "Brute" && tab() != "Brute", "Shift+Tab ends the offer");
	offer();
	(void)JumpService::Nearest(play, Kind::Enemy);
	Check(said == "Fallen" && tab() == "Quill Rat", "so does Ctrl+Tab");
	offer();
	JumpService::Withdraw();
	Check(tab() == "Fallen", "and a way found");
	JumpService::OfferInstead(3);
	Check(tab() != "Brute", "with no offer standing none is made by another taking its place");
	offer(2);
	JumpService::OfferInstead(3);
	Check(tab() == "Brute", "the one that took the place of the one named is offered");
	offer();
	Sleep(20);
	held.Choose(monsters[1].entity, CurrentTarget::Source::Step, GetTickCount64());
	Check(tab() != "Brute", "and another target chosen");
	offer();
	standing = {Start.x, Start.y + 6};
	Check(tab() == "Fallen", "and getting more than five subtiles away");
	offer();
	standing = {Start.x, Start.y + 5};
	Check(tab() == "Brute", "not five");
	offer(9);
	Check(tab() == "Fallen", "one that is gone is not waited for");
	offer();
	++play.level;
	Check(tab() == "Fallen", "nor kept for another level");
	monsters.clear();
}
}

int main() {
	Order();
	Suggestion();
	Offers();
	Passed();
	return 0;
}
