#include "jump_service.h"

#include "combat_target.h"
#include "ground_items.h"
#include "known_ground_service.h"
#include "level_fixture.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "movement_service.h"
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
std::string said, over; // over: the kind of news the last answer took over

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
std::vector<CombatTarget::Candidate> Monsters(const Scene&) { return {}; }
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
namespace D2RAccess::GroundItems::LootFilter { bool Active() { return false; } }
namespace D2RAccess::MapSurveyService {
bool Known(std::vector<Landmark>& landmarks) { landmarks = listed; return true; }
std::string ChooseAndSay(const Landmark& landmark, CurrentTarget::Source source, const std::string&) {
	held.Choose(landmark.entity, source, GetTickCount64());
	return said = landmark.entity.name;
}
}
namespace D2RAccess::TargetService { CurrentTarget::Holder& Held() { return held; } }
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool) { said = text; }
void SpeakOver(std::string_view text, std::string_view kind) { said = text; over = kind; }
}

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

// An answer about enemies takes over an unheard death; one about anything else does not.
void Followed() {
	Begin({Place(1, 0)});
	over.clear();
	Check(!JumpService::Step(play, Jump::Kind::Enemy, 1) && over == "fight", "no enemies takes over the news of a death");
	over.clear();
	said.clear();
	Check(!JumpService::Step(play, Jump::Kind::Loot, 1) && !said.empty() && over.empty(), "no loot does not");
}

int main() {
	Order();
	Suggestion();
	Followed();
	Passed();
	return 0;
}
