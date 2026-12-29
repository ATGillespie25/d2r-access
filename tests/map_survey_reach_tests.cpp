// What of the scanner's list is left out as cut off on foot, and what is put in its place.
#include "map_survey_reach.h"
#include "map_survey_service.h"

#include "detour_service.h"
#include "level_memory.h"
#include "speech_strings.h"
#include "test_support.h"

#include <algorithm>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace D2RAccess;
using EntityModel::Category, EntityModel::Entity, EntityModel::Kind;
namespace {
std::set<uint32_t> cutOff;                                   // ids with no way on foot
std::map<uint32_t, LevelRoute::Destination> pads;            // where a pad leads
std::map<uint32_t, int> padSteps;                            // the way to a room through pads
std::vector<std::vector<uint32_t>> detourAsked;              // the rooms of each question for detours
std::vector<Entity> detours;                                 // the answer to a question with rooms in it
}
namespace D2RAccess::LevelMemory {
std::vector<bool> CutOff(const CollisionWorld::World&, const std::vector<const Entity*>& things) {
	std::vector<bool> result;
	for (const auto* thing : things) result.push_back(cutOff.contains(thing->id));
	return result;
}
LevelRoute::Destination PadLeads(const CollisionWorld::World&, const Entity& pad) {
	const auto found = pads.find(pad.id);
	return found == pads.end() ? LevelRoute::Destination::Unknown : found->second;
}
std::vector<int> PadSteps(const CollisionWorld::World&, const std::vector<const Entity*>& rooms) {
	std::vector<int> result;
	for (const auto* room : rooms) result.push_back(padSteps.contains(room->id) ? padSteps[room->id] : -1);
	return result;
}
}
namespace D2RAccess::DetourService {
std::vector<Entity> Find(const CollisionWorld::World&, const std::vector<Entity>& cut, bool) {
	std::vector<uint32_t> ids;
	for (const auto& room : cut) ids.push_back(room.id);
	detourAsked.push_back(ids);
	return cut.empty() ? std::vector<Entity>{} : detours;
}
}
namespace {
MapSurvey::Landmark Thing(uint32_t id, Category category, double straight, int steps = -1) {
	MapSurvey::Landmark landmark;
	landmark.entity.id = id;
	landmark.entity.kind = category == Category::Interactable ? Kind::Object : Kind::Room;
	landmark.entity.category = category;
	landmark.straightLine = straight;
	landmark.steps = steps;
	landmark.reachable = steps >= 0;
	return landmark;
}
Entity Unexplored(uint32_t id) { return Thing(id, Category::UnexploredRoom, 0).entity; }
std::vector<uint32_t> Ids(const std::vector<MapSurvey::Landmark>& landmarks) {
	std::vector<uint32_t> ids;
	for (const auto& landmark : landmarks) ids.push_back(landmark.entity.id);
	return ids;
}
std::vector<uint32_t> Ids(const std::vector<Entity>& things) {
	std::vector<uint32_t> ids;
	for (const auto& thing : things) ids.push_back(thing.id);
	return ids;
}
using List = std::vector<uint32_t>;

void Filter(const CollisionWorld::World& world) {
	cutOff = {1, 2};
	std::vector<MapSurvey::Landmark> landmarks{Thing(1, Category::Interactable, 5, 9), Thing(2, Category::Interactable, 6), Thing(3, Category::Interactable, 7)};
	MapSurveyService::LeaveOutCutOff(nullptr, world, landmarks);
	Check(Ids(landmarks) == List{1, 3}, "only what has no steps to it and is cut off is left out");
}

void ShutRooms(const CollisionWorld::World& world) {
	cutOff = {5, 6};
	Entity explored = Unexplored(6);
	explored.category = Category::Room;
	std::vector<Entity> rooms{Unexplored(4), Unexplored(5), explored};
	const auto left = MapSurveyService::LeaveOutShutRooms(nullptr, world, rooms);
	Check(Ids(rooms) == List{4, 6} && Ids(left) == List{5}, "an unexplored room with no way in is left out and handed back, an explored one stays");
}

void Detours(const CollisionWorld::World& world) {
	std::vector<RoomCatalogue::Entry> entries(2);
	entries[0].number = 7;
	entries[1].number = 8;
	entries[1].explored = true;
	const auto all = RoomCatalogue::Entities(entries, "Area %d", "Unexplored area %d");
	Check(all.size() == 2 && all[0].category == Category::UnexploredRoom, "the level's rooms as the scanner names them");
	cutOff = {all[0].id, all[1].id};
	detours = {Unexplored(20), Unexplored(21)};
	detourAsked.clear();
	std::vector<Entity> rooms{Unexplored(4)};
	MapSurveyService::AddDetours(nullptr, world, entries, rooms, {Unexplored(5)}, false);
	Check(Ids(rooms) == List{4, 20, 21} && detourAsked == std::vector<List>{{5}}, "the ways round to the rooms left out are listed with the rest");
	rooms = {Unexplored(4)};
	detourAsked.clear();
	MapSurveyService::AddDetours(nullptr, world, entries, rooms, {}, true);
	Check(Ids(rooms) == List{4} && detourAsked.size() == 1, "with something unexplored in reach no more is looked for");
	rooms.clear();
	detourAsked.clear();
	MapSurveyService::AddDetours(nullptr, world, entries, rooms, {}, false);
	Check(rooms.empty() && detourAsked.size() == 1, "nor on a level mostly shown");
	detourAsked.clear();
	MapSurveyService::AddDetours(nullptr, world, entries, rooms, {}, true);
	Check(Ids(rooms) == List{20} && detourAsked == std::vector<List>{{}, {all[0].id}}, "else the nearest way to any unexplored room of the level");
}

void Pads(const CollisionWorld::World& world) {
	pads = {{30, LevelRoute::Destination::Been}, {31, LevelRoute::Destination::New}};
	padSteps = {{33, 12}};
	std::vector<MapSurvey::Landmark> landmarks{Thing(30, Category::Interactable, 1, 1), Thing(31, Category::Interactable, 2, 2),
		Thing(32, Category::UnexploredRoom, 20), Thing(33, Category::UnexploredRoom, 40)};
	landmarks[0].entity.padClass = landmarks[1].entity.padClass = 192;
	const auto before = landmarks;
	MapSurveyService::PadWays(world, landmarks);
	const auto& strings = Strings::Current();
	Check(landmarks[0].detail == strings.padLeadsBeen && landmarks[1].detail == strings.padLeadsNew, "a pad says where it leads");
	Check(Ids(landmarks) == List{30, 31, 33, 32} && landmarks[2].steps == 12 && landmarks[2].reachable && landmarks[2].alongWay && !landmarks[3].reachable,
		"a room past pads is as far as the way through them, and sorted by it");
	MapSurveyService::SetPadLeads(false);
	MapSurveyService::SetPadSteps(false);
	landmarks = before;
	MapSurveyService::PadWays(world, landmarks);
	Check(landmarks[0].detail.empty() && Ids(landmarks) == List{30, 31, 32, 33}, "both can be switched off");
	Check(!MapSurveyService::PadLeads() && !MapSurveyService::PadSteps() && !MapSurveyService::ReachFilter(), "the switches answer for themselves");
}
}

int main() {
	const CollisionWorld::World world;
	Filter(world);
	ShutRooms(world);
	Detours(world);
	Pads(world);
	Passed();
	return 0;
}
