#include "room_service.h"
#include "input_actions.h"
#include "service_keys.h"
#include "async_log.h"
#include "body_state.h"
#include "entity_model.h"
#include "game_session.h"
#include "generated/level_flags.h"
#include "input_direction.h"
#include "level_exit_layout.h"
#include "native_entities.h"
#include "native_world.h"
#include "play_screen.h"
#include "room_sides.h"
#include "rooms.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "terrain_service.h"
#include "tutorial.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::RoomService {
namespace {
using Play::Lifecycle;

enum class Command { None, On, Off, Toggle, Status };

// Levels.txt DrlgType: 1 is a maze assembled from LvlPrest cells, so one
// streamed room is one chamber. Types 2 and 3 subdivide a hand-built or open
// level, where a room boundary means nothing on the ground.
constexpr int32_t MazeDrlgType = 1, OutdoorDrlgType = 3;
// Walking into a room is slow; nothing here needs the 50 ms UI poll.
constexpr uint64_t PollMs = 250;

std::mutex g_mutex;
const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<Command> g_command{Command::None};
// Off unless asked for: the key that describes the room answers all the same.
std::atomic<bool> g_enabled{false}, g_asked{false};
// Ways out told by the map's sides, the room's own walls, instead of by their
// bearing from the player.
std::atomic<bool> g_mapSides{true};
bool MapSidesOn() { return g_mapSides.load(std::memory_order_relaxed); }
bool g_supported = false;
Rooms::Hysteresis g_rooms;
uint64_t g_nextPoll = 0;

void Forget() { g_rooms.Forget(); }

void OnSession(const D2RL::PluginContext*, const GameSession::Event&) {
	std::lock_guard lock(g_mutex);
	Forget();
}
const char* Where(CollisionWorld::Position player, CollisionWorld::Position target) {
	const CollisionWorld::Position offset{target.x - player.x, target.y - player.y};
	return SpokenDirection::Of(MapSidesOn() ? RoomSides::MapSide(offset) : offset, Strings::Current());
}
// A passage is said by its wall on the map's sides, else by its bearing.
const char* Where(CollisionWorld::Position player, const Rooms::Opening& opening) {
	return MapSidesOn() ? SpokenDirection::Of(RoomSides::Wall(opening), Strings::Current()) : Where(player, opening.centre);
}
// A way out never taken is tagged: an opening into a chamber never stood in,
// an exit into a level with no room seen yet. `docs/exploration.md`
std::string Tagged(const std::string& label, bool unexplored) {
	if (!unexplored) return label;
	char text[256]{};
	std::snprintf(text, sizeof text, Strings::Current().wayUnexplored, label.c_str());
	return text;
}
bool UnexploredExit(const EntityModel::Entity& exit) {
	return exit.destinationLevel != 0 && !TerrainService::Known(static_cast<int>(exit.destinationLevel));
}
void TagOpenings(const CollisionWorld::World& world, int level, Rooms::Room& room) {
	for (auto& opening : room.openings) {
		const int index = world.RoomAt(static_cast<int>(opening.across.x), static_cast<int>(opening.across.y));
		if (index < 0) continue;
		const auto& across = world.rooms[static_cast<size_t>(index)];
		opening.unexplored = !TerrainService::Visited(level,
			across.x / LevelExitLayout::SubtilesPerTile, across.y / LevelExitLayout::SubtilesPerTile);
	}
}
// The level exits standing inside this room keep their own names; every other
// way out is spoken as a direction alone.
void AppendWarps(const Lifecycle& state, const Rooms::Room& room, CollisionWorld::Position player, std::string& line) {
	const auto& strings = Strings::Current();
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities)) return;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Exit || !room.Contains(entity.position)) continue;
		char text[192]{};
		std::snprintf(text, sizeof text, strings.roomExitNamed, Tagged(entity.name, UnexploredExit(entity)).c_str(), Where(player, entity.position));
		if (!line.empty()) line += strings.listSeparator;
		line += text;
	}
}
// "Exits: to the left, ahead, Den of Evil to the right" -- every way out of
// the room, the plain openings by direction and the level exits by name.
void Announce(const Lifecycle& state, const CollisionWorld::World& world, const Rooms::Room& room, const char* why) {
	const auto& strings = Strings::Current();
	std::string line;
	for (const auto& opening : room.openings) {
		if (!line.empty()) line += strings.listSeparator;
		line += Tagged(Where(world.player, opening), opening.unexplored);
	}
	AppendWarps(state, room, world.player, line);
	char text[512]{};
	if (line.empty()) std::snprintf(text, sizeof text, "%s", strings.roomNoExits);
	else std::snprintf(text, sizeof text, strings.roomExits, line.c_str());
	ScreenReader::Speak(text, true);
	AsyncLog::InfoF(g_context, "[room] %s at=%d,%d size=%dx%d openings=%zu level=%d -> %s",
		why, room.x, room.y, room.width, room.height, room.openings.size(), state.level, text);
}
// BACK+Y: the room the player stands in, asked for. Answers whether or not the
// automatic announcements are on -- that toggle is about speaking unasked.
void Layout(const Lifecycle& state) {
	Tutorial::Post(Tutorial::Signal::RoomWays);
	const auto& strings = Strings::Current();
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) {
		ScreenReader::Speak(strings.roomsUnavailable, true);
		AsyncLog::InfoF(g_context, "[room] layout asked: world unavailable level=%d", state.level);
		return;
	}
	Rooms::Room room;
	const bool maze = Maze(state.level);
	// An inside level built as one map (the Throne of Destruction) is split into chambers
	// at the gaps in its walls: players find their way out with this (a tester, 2026-10-30).
	const bool oneMap = !maze && Generated::FindLevelFlags(static_cast<int32_t>(state.level)).inside;
	std::vector<Rooms::Doorway> doorways;
	if (oneMap) doorways = Rooms::Doorways(world);
	if (maze ? !Rooms::Describe(world, world.player, room) : !oneMap || !Rooms::Chamber(world, world.player, doorways, room)) {
		ScreenReader::Speak(strings.roomOutside, true);
		AsyncLog::InfoF(g_context, "[room] layout asked: not in a dungeon room level=%d maze=%u",
			state.level, maze ? 1u : 0u);
		return;
	}
	TagOpenings(world, state.level, room);
	if (oneMap) AsyncLog::InfoF(g_context, "[room] chamber: %zu floor cells, %zu doorways loaded",
		static_cast<size_t>(std::count(room.area.begin(), room.area.end(), uint8_t{1})), doorways.size());
	Announce(state, world, room, oneMap ? "asked in a chamber" : "asked");
}
auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg == "layout") g_asked = true;
	else if (arg.empty() || arg == "status") g_command = Command::Status;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
auto Toggle(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void*) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) return D2RL::Input::ActionResult::Ignored;
	g_command = Command::Toggle;
	return D2RL::Input::ActionResult::Handled;
}
}
bool Maze(int level) {
	return Generated::FindLevelFlags(static_cast<int32_t>(level)).drlgType == MazeDrlgType;
}
bool Outdoor(int level) {
	return Generated::FindLevelFlags(static_cast<int32_t>(level)).drlgType == OutdoorDrlgType;
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	g_supported = NativeWorld::Initialize(context) && NativeEntities::Initialize(context);
	(void)context->RegisterConsoleCommand("access-rooms",
		Console, "Room ways out: status, layout to hear the room you are in. Ctrl+M; BACK+Y on the pad.");
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		const auto action = Registration(ServiceKeys::RoomsToggle, Toggle);
		D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
		if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
	}
	if (!GameSession::Subscribe("rooms", GameSession::Places, OnSession)) return false;
	AsyncLog::InfoF(context, "[room] supported=%u", g_supported ? 1u : 0u);
	return g_supported;
}

void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	const auto command = g_command.exchange(Command::None);
	// Both sources are taken every tick, in a menu too, so a press made there
	// cannot be answered later.
	const bool asked = InputDirection::TakeBackWith(InputDirection::FaceButton::Y) || g_asked.exchange(false);
	if (command != Command::None) {
		if (command != Command::Status) {
			g_enabled = command == Command::On || (command == Command::Toggle && !g_enabled);
			std::lock_guard lock(g_mutex);
			Forget();
		}
		const auto& strings = Strings::Current();
		ScreenReader::Speak(!g_supported ? strings.roomsUnavailable
			: g_enabled ? strings.roomsEnabled : strings.roomsDisabled, true);
		AsyncLog::InfoF(context, "[room] enabled=%u supported=%u", g_enabled ? 1u : 0u, g_supported ? 1u : 0u);
		return;
	}
	if (!g_supported) {
		if (asked) ScreenReader::Speak(Strings::Current().roomsUnavailable, true);
		return;
	}
	const uint64_t now = GetTickCount64();
	const Lifecycle state = GameSession::Now();
	// An asked-for readout answers even while the UI reader is talking; the
	// automatic one waits, exactly as the entity scan and its proximity poll do.
	if (asked && state.ready && PlayScreen::InPlay()) {
		std::lock_guard lock(g_mutex);
		Layout(state);
	}
	if (!g_enabled || uiOwnsSpeech || now - g_nextPoll < PollMs) return;
	g_nextPoll = now;
	if (!state.ready || !Maze(state.level) || !PlayScreen::InPlay()) return;
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	Rooms::Room room;
	const bool inRoom = Rooms::Describe(world, world.player, room);
	std::lock_guard lock(g_mutex);
	if (!g_rooms.Observe(inRoom ? Rooms::RoomKey{room.x, room.y, true} : Rooms::RoomKey{},
		world.player, BodyState::Now().body == BodyState::Body::Standing)) return;
	TagOpenings(world, state.level, room);
	Announce(state, world, room, "entered");
}

void Unregister() {
	GameSession::Unsubscribe(OnSession);
	if (g_input) for (const auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	std::lock_guard lock(g_mutex);
	Forget();
	g_enabled = false; g_asked = false; g_mapSides = true; g_supported = false; g_nextPoll = 0;
	g_input = nullptr; g_context = nullptr;
}

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Enabled() { return g_enabled; }
void SetEnabled(bool enabled) { g_command = enabled ? Command::On : Command::Off; }
bool MapSides() { return g_mapSides.load(std::memory_order_relaxed); }
void SetMapSides(bool enabled) { g_mapSides.store(enabled, std::memory_order_relaxed); }
}
