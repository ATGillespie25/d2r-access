#include "map_survey_reach.h"
#include "map_survey_service.h"

#include "async_log.h"
#include "detour_service.h"
#include "level_memory.h"
#include "play_scene.h"
#include "speech_strings.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <utility>

namespace D2RAccess::MapSurveyService {
namespace {
using Play::Format;

// The filter for what cannot be reached.
std::atomic<bool>    g_reachFilter{ false };
std::atomic<bool>    g_padLeads{ true }, g_padSteps{ true }; // the Arcane Sanctuary's teleport pads (PadWays)
// What the filter last left out, so the log says it once and not at every key.
size_t               g_cutLogged = 0;
int                  g_cutLevel = 0;
std::vector<uint32_t> g_shutRooms; // the unexplored rooms last left out, by number
int                  g_shutRoomsLevel = 0;
size_t g_detoursLogged = 0;
}

void LeaveOutCutOff(const D2RL::PluginContext* context, const CollisionWorld::World& world, std::vector<MapSurvey::Landmark>& landmarks) {
	std::vector<const EntityRadar::Entity*> things;
	things.reserve(landmarks.size());
	for (const auto& landmark : landmarks) things.push_back(&landmark.entity);
	const auto cut = LevelMemory::CutOff(world, things);
	std::vector<MapSurvey::Landmark> listed;
	listed.reserve(landmarks.size());
	std::string names;
	size_t out = 0;
	constexpr size_t Named = 12; // enough to find a thing left out wrongly; the rest are counted
	for (size_t i = 0; i < landmarks.size(); ++i) {
		if (landmarks[i].reachable || !cut[i]) { listed.push_back(std::move(landmarks[i])); continue; }
		const auto& entity = landmarks[i].entity;
		if (out++ < Named) names += Format(" %s@%.0f,%.0f", entity.name.c_str(), entity.position.x, entity.position.y);
	}
	if (out != g_cutLogged || world.level != g_cutLevel) {
		g_cutLogged = out;
		g_cutLevel = world.level;
		AsyncLog::InfoF(context, "[survey] reach filter: %zu of %zu cut off from %.0f,%.0f and left out:%s%s",
			out, landmarks.size(), world.player.x, world.player.y, names.c_str(), out > Named ? " ..." : "");
	}
	landmarks = std::move(listed);
}

std::vector<EntityRadar::Entity> LeaveOutShutRooms(const D2RL::PluginContext* context, const CollisionWorld::World& world,
	std::vector<EntityRadar::Entity>& rooms) {
	std::vector<EntityRadar::Entity> left;
	std::vector<const EntityRadar::Entity*> unexplored;
	for (const auto& room : rooms)
		if (room.category == EntityRadar::Category::UnexploredRoom) unexplored.push_back(&room);
	if (unexplored.empty()) return left;
	const auto cut = LevelMemory::CutOff(world, unexplored);
	std::vector<uint32_t> shut;
	for (size_t i = 0; i < unexplored.size(); ++i)
		if (cut[i]) { shut.push_back(unexplored[i]->id); left.push_back(*unexplored[i]); }
	std::erase_if(rooms, [&](const EntityRadar::Entity& room) {
		return room.category == EntityRadar::Category::UnexploredRoom && std::find(shut.begin(), shut.end(), room.id) != shut.end(); });
	if (shut == g_shutRooms && world.level == g_shutRoomsLevel) return left;
	g_shutRooms = shut;
	g_shutRoomsLevel = world.level;
	std::string numbers;
	for (const auto number : shut) numbers += Format(" %u", number);
	AsyncLog::InfoF(context, "[survey] level %d: %zu unexplored rooms with no way in from %.0f,%.0f left out:%s", world.level,
		shut.size(), world.player.x, world.player.y, numbers.c_str());
	return left;
}

void AddDetours(const D2RL::PluginContext* context, const CollisionWorld::World& world, const std::vector<RoomCatalogue::Entry>& entries,
	std::vector<EntityRadar::Entity>& rooms, const std::vector<EntityRadar::Entity>& left, bool mostlyUnseen) {
	auto detours = DetourService::Find(world, left, mostlyUnseen);
	const auto unexplored = [](const EntityRadar::Entity& room) { return room.category == EntityRadar::Category::UnexploredRoom; };
	if (detours.empty() && mostlyUnseen && std::none_of(rooms.begin(), rooms.end(), unexplored)) {
		const Strings::Table& strings = Strings::Current();
		auto all = RoomCatalogue::Entities(entries, strings.surveyRoom, strings.surveyRoomUnexplored);
		std::erase_if(all, [&](const EntityRadar::Entity& room) { return !unexplored(room); });
		std::vector<const EntityRadar::Entity*> things;
		for (const auto& room : all) things.push_back(&room);
		const auto cut = LevelMemory::CutOff(world, things);
		std::vector<EntityRadar::Entity> beyond;
		for (size_t i = 0; i < all.size(); ++i) if (cut[i]) beyond.push_back(all[i]);
		detours = DetourService::Find(world, beyond, true);
		if (detours.size() > 1) detours.resize(1);
	}
	if (detours.size() != g_detoursLogged) {
		g_detoursLogged = detours.size();
		AsyncLog::InfoF(context, "[survey] level %d: %zu unexplored rooms by way of a neighbouring level from %.0f,%.0f%s%s", world.level,
			detours.size(), world.player.x, world.player.y, detours.empty() ? "" : ", nearest: ", detours.empty() ? "" : detours.front().name.c_str());
	}
	rooms.insert(rooms.end(), detours.begin(), detours.end());
}

void PadWays(const CollisionWorld::World& world, std::vector<MapSurvey::Landmark>& landmarks) {
	const Strings::Table& strings = Strings::Current();
	if (g_padLeads)
		for (auto& landmark : landmarks) {
			const auto leads = landmark.entity.padClass ? LevelMemory::PadLeads(world, landmark.entity) : LevelRoute::Destination::Unknown;
			if (leads != LevelRoute::Destination::Unknown) landmark.detail = leads == LevelRoute::Destination::Been ? strings.padLeadsBeen : strings.padLeadsNew;
		}
	if (!g_padSteps) return;
	std::vector<MapSurvey::Landmark*> unexplored;
	std::vector<const EntityRadar::Entity*> rooms;
	for (auto& landmark : landmarks)
		if (landmark.entity.kind == EntityRadar::Kind::Room && landmark.entity.category == EntityRadar::Category::UnexploredRoom) {
			unexplored.push_back(&landmark);
			rooms.push_back(&landmark.entity);
		}
	const auto steps = LevelMemory::PadSteps(world, rooms);
	bool found = false;
	for (size_t i = 0; i < steps.size(); ++i) {
		if (steps[i] < 0) continue;
		unexplored[i]->steps = steps[i];
		unexplored[i]->reachable = unexplored[i]->alongWay = found = true;
	}
	if (found) MapSurvey::Sort(landmarks);
}

bool ReachFilter() { return g_reachFilter.load(); }
bool PadLeads() { return g_padLeads.load(); }
void SetPadLeads(bool on) { g_padLeads = on; }
bool PadSteps() { return g_padSteps.load(); }
void SetPadSteps(bool on) { g_padSteps = on; }
void SetReachFilter(bool on) { g_reachFilter = on; }
}
