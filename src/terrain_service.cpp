#include "terrain_service.h"
#include "async_log.h"
#include "body_state.h"
#include "entity_model.h"
#include "detour_service.h"
#include "exploration_store_service.h"
#include "forget_question.h"
#include "game_session.h"
#include "game_window.h"
#include "input_actions.h"
#include "input_direction.h"
#include "jump_service.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "level_exit_layout.h"
#include "native_automap.h"
#include "native_entities.h"
#include "native_level_exits.h"
#include "native_world.h"
#include "navigation_policy.h"
#include "panel_state.h"
#include "place_discovery.h"
#include "collision_world.h"
#include "play_screen.h"
#include "room_floor.h"
#include "room_graph.h"
#include "screen_reader.h"
#include "service_keys.h"
#include "speech_strings.h"
#include "terrain_overview.h"
#include "test_mode.h"
#include "tutorial.h"
#include "typing_guard.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::TerrainService {
namespace {
using Play::Lifecycle;

// Rooms stream in as the player walks, which is slow: the same cadence the room announcer uses.
constexpr uint64_t PollMs = 250;
// Log the explored count again once it has grown by this share of the level.
constexpr size_t LogGrowthPercent = 10;
// The memory reaches the disk this often while it changes, and on every level
// change and shutdown; a crash loses at most this much walking.
constexpr uint64_t SaveIntervalMs = 30000;

const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<bool> g_asked{false};
// A press of the key that forgets, as the loader told of it. Any thread.
struct ForgetPress { uint32_t key = 0; D2RL::Input::Modifier modifier = D2RL::Input::Modifier::None; bool repeat = false; };
std::atomic<std::optional<ForgetPress>> g_forgetAsked;
ForgetQuestion::Question g_forget; // stands until anything else happens
// Distances are spoken by the same rule as the entity scan and the exit review.
const EntityModel::Settings g_scan;
uint64_t g_nextPoll = 0, g_nextSave = 0;
uint32_t g_loggedLevel = 0;
std::string_view g_worldStage;
size_t g_loggedRooms = 0;
uint32_t g_warnedLevel = 0;
std::filesystem::path g_directory; // for the start line in the log
bool g_supported = false;
uint32_t g_checkedLevel = 0; // grid-origin cross-check done for this level

void OnSession(const D2RL::PluginContext* context, const GameSession::Event& event) {
	// A new session is a new map: what was walked in the old one is on disk.
	const bool newSession = event.now.session != event.before.session
		|| event.kind == GameSession::Kind::Joined || event.kind == GameSession::Kind::Left;
	ExplorationStore::LeaveLevel(context);
	g_checkedLevel = 0;
	if (newSession) {
		ExplorationStore::NewGame();
		PlaceDiscovery::NewGame();
		g_loggedLevel = 0;
		g_loggedRooms = 0;
	}
}
bool Playing() {
	return PlayScreen::InPlay();
}
std::string LevelName(uint32_t level, const Strings::Table& strings) {
	auto name = NativeEntities::LevelName(level);
	return name.empty() ? strings.exitUnnamed : name;
}
// The level's own rect is the union of its rooms; a disagreement means the
// layout was read while the game was rebuilding it, so say so once.
void CheckBounds(const D2RL::PluginContext* context, const NativeLevelExits::Layout& native,
	const NativeLevelExits::TileRect& box) {
	if (native.level == g_warnedLevel || (box.x == native.rect.x && box.y == native.rect.y
		&& box.width == native.rect.width && box.height == native.rect.height)) return;
	g_warnedLevel = native.level;
	AsyncLog::WarnF(context, "[terrain] level=%u rect=%d,%d %dx%d differs from the room union %d,%d %dx%d",
		native.level, native.rect.x, native.rect.y, native.rect.width, native.rect.height,
		box.x, box.y, box.width, box.height);
}
// The unexplored rooms H leaves out for having no way in: with those counted the overview said "61 percent explored" where H
// said "No unexplored ground" (2026-12-30). None while H names a way to one through a neighbouring level. Returns how many.
size_t MarkShut(const Lifecycle& state, const CollisionWorld::World& world, const std::vector<NativeRooms::Room>& rooms, TerrainOverview::Layout& layout) {
	// Those without floor first: no neighbouring level leads to them either.
	const auto floorless = FloorlessRooms(state.level, rooms);
	size_t shut = 0;
	for (size_t i = 0; i < rooms.size(); ++i)
		if (!layout.rooms[i].explored && std::ranges::find(floorless, rooms[i].id, &NativeRooms::Room::id) != floorless.end()) {
			layout.rooms[i].shut = true;
			++shut;
		}
	std::vector<EntityModel::Entity> unexplored;
	std::vector<size_t> at;
	for (size_t i = 0; i < rooms.size(); ++i) {
		if (layout.rooms[i].explored || layout.rooms[i].shut) continue;
		unexplored.push_back({.id = static_cast<uint32_t>(i), .kind = EntityModel::Kind::Room, .placeId = rooms[i].id,
			.category = EntityModel::Category::UnexploredRoom});
		at.push_back(i);
	}
	std::vector<MapSurvey::Landmark> listed;
	KnownGround::Ids enterable;
	if (unexplored.empty() || !JumpService::Unexplored(state, listed, enterable)
		|| std::ranges::any_of(listed, [](const auto& place) { return DetourService::IsDetour(place.entity); })) return shut;
	std::vector<const EntityModel::Entity*> things;
	for (const auto& room : unexplored) things.push_back(&room);
	const auto cut = LevelMemory::CutOff(world, things);
	for (size_t i = 0; i < cut.size(); ++i) layout.rooms[at[i]].shut = cut[i];
	return shut + static_cast<size_t>(std::ranges::count(cut, true));
}
// One spoken summary of the level around the player.
void Overview(const D2RL::PluginContext* context, const Lifecycle& state) {
	Tutorial::Post(Tutorial::Signal::Terrain);
	const auto& strings = Strings::Current();
	CollisionWorld::World world;
	NativeLevelExits::Layout native;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)
		|| !NativeEntities::ReadLayout(state.player, true, native)) {
		ScreenReader::Speak(strings.terrainUnavailable, true);
		AsyncLog::InfoF(context, "[terrain] layout unavailable level=%d", state.level);
		return;
	}
	std::vector<NativeRooms::Room> rooms;
	rooms.reserve(native.rooms.size());
	for (const auto& room : native.rooms)
		rooms.push_back({room.rect.x, room.rect.y, room.rect.width, room.rect.height, NativeRooms::Identity(room.rect.x, room.rect.y)});
	// Explored as the tracker counts it: stood in or drawn on the automap.
	// Not every room the game streamed: outdoors that is most of the level, and the
	// overview said 100 percent with a dozen rooms still blank (a tester, 2026-10-17).
	auto charted = NativeAutomap::RevealedRooms(rooms);
	if (charted) ExplorationStore::HideForgotten(native.level, *charted);
	const auto explored = NavigationPolicy::Explored(VisitedRooms(state.level, rooms), charted ? &*charted : nullptr, rooms, world.player);
	ExplorationStore::RecordDrawable();
	// The spoken share counts the cells the automap has drawn over those it can draw (a tester,
	// 2026-10-24: walkable tiles never filled up); without them it falls back to rooms.
	const auto measured = ExplorationStore::Measured(native.level);
	std::vector<std::vector<AutomapCells::Point>> listed;
	listed.reserve(rooms.size());
	for (const auto& room : rooms) {
		if (const auto found = measured.find(room.id); found != measured.end()) {
			listed.push_back(found->second);
			continue;
		}
		// Not streamed this game: whatever the automap kept of it counts as drawn.
		std::vector<AutomapCells::Point> area;
		for (int y = room.tileY; y < room.tileY + room.tileHeight; ++y)
			for (int x = room.tileX; x < room.tileX + room.tileWidth; ++x) area.push_back({x, y});
		listed.push_back(std::move(area));
	}
	// A room not streamed this game keeps the count measured in an earlier one.
	const auto stored = [&](const NativeRooms::Room& room) { return ExplorationStore::Drawable(native.level, room.tileX, room.tileY); };
	const auto drawn = NativeAutomap::DrawnTiles(listed);
	const auto hidden = ExplorationStore::Hidden(native.level);
	TerrainOverview::Layout layout;
	layout.rooms.reserve(native.rooms.size());
	for (size_t i = 0; i < rooms.size(); ++i) {
		const auto& room = rooms[i];
		TerrainOverview::Room entry{{room.tileX, room.tileY, room.tileWidth, room.tileHeight},
			std::any_of(explored.begin(), explored.end(), [&](const NativeRooms::Room& known) { return known.id == room.id; })};
		if (drawn) {
			entry.measured = measured.contains(room.id);
			entry.drawable = entry.measured ? listed[i].size() : 0;
			entry.drawn = (*drawn)[i];
			if (!entry.measured && stored(room)) {
				entry.measured = true;
				entry.drawable = stored(room);
				entry.drawn = std::min(entry.drawn, entry.drawable);
			}
			// The automap still shows a room the player forgot; it is drawn again once explored again.
			if (!entry.explored && hidden.contains(room.id)) entry.drawn = 0;
		}
		entry.frontier = std::any_of(explored.begin(), explored.end(),
			[&](const NativeRooms::Room& known) { return RoomGraph::Touching(known, room); });
		layout.rooms.push_back(entry);
	}
	const size_t shut = MarkShut(state, world, rooms, layout);
	for (const auto& neighbour : native.neighbours)
		layout.neighbours.push_back({neighbour.rect, LevelName(neighbour.level, strings)});
	const auto summary = TerrainOverview::Describe(layout, world.player);
	if (!summary.valid) {
		ScreenReader::Speak(strings.terrainUnavailable, true);
		AsyncLog::InfoF(context, "[terrain] off the room grid at=%.0f,%.0f level=%u rooms=%zu",
			world.player.x, world.player.y, native.level, native.rooms.size());
		return;
	}
	CheckBounds(context, native, summary.box);
	// The places the scanner has logged here, as the automap shows them (a tester, 2026-10-14).
	std::vector<TerrainOverview::Landmark> landmarks;
	for (const auto& place : KnownPlaces(state.level, rooms))
		landmarks.push_back({PlaceLabel(place), {place.position.x - world.player.x, place.position.y - world.player.y}});
	const auto text = TerrainOverview::Speak(summary, LevelName(native.level, strings), g_scan, strings, landmarks);
	ScreenReader::Speak(text, true);
	std::string legs;
	for (const auto& leg : summary.legs) {
		char entry[96]{};
		std::snprintf(entry, sizeof entry, " edge=%.0f unexplored=%.0f border=%s", leg.edge,
			leg.hasUnexplored ? leg.unexplored : 0.0, leg.border.empty() ? "-" : leg.border.c_str());
		legs += entry;
	}
	AsyncLog::InfoF(context, "[terrain] at=%.0f,%.0f level=%u box=%d,%d %dx%d place=%zu rooms=%zu/%zu (charted %zu, streamed %zu, shut %zu) percent=%d (drawn %zu of %zu drawable tiles, estimated %zu%s) landmarks=%zu%s -> %s",
		world.player.x, world.player.y, native.level, summary.box.x, summary.box.y,
		summary.box.width, summary.box.height, summary.place, explored.size(), native.rooms.size(),
		charted ? charted->size() : 0, ExplorationStore::Count(native.level), shut, summary.percent, summary.drawnTiles, summary.drawableTiles, summary.estimatedTiles,
		summary.byTiles ? "" : ", by rooms", landmarks.size(), legs.c_str(), text.c_str());
}
// Why the world can or cannot be read, on change only: the evidence for a session where nothing answers.
void LogWorld(const D2RL::PluginContext* context, const Lifecycle& state, const NativeWorld::Diagnostics& read) {
	if (g_worldStage == read.stage) return;
	g_worldStage = read.stage;
	AsyncLog::InfoF(context, "[world] status=%s expectedPlayer=%u actualPlayer=%u expectedLevel=%d actualLevel=%d position=%d,%d movement=%04X",
		read.stage, state.player, read.playerId, state.level, read.level, read.x, read.y, read.movementMask);
}
// Which of the rooms loaded now have no ground to stand on, for later games too: which ground can be walked is otherwise learnt
// anew in each, and H offered eleven rooms of cliff again (2026-12-30, docs/exploration.md#rooms-without-floor).
void NoteFloors(const D2RL::PluginContext* context, const NativeLevelExits::Layout& native, const CollisionWorld::World& world) {
	std::string without, after;
	for (const auto& room : native.rooms) {
		if (!room.active) continue;
		const auto& r = room.rect;
		const auto floor = RoomFloor::Of(world, NativeRooms::Subtiles({r.x, r.y, r.width, r.height}));
		if (ExplorationStore::SetFloor(native.level, r.x, r.y, floor))
			(floor == ExploredRooms::Floor::None ? without : after) += " " + std::to_string(r.x) + "," + std::to_string(r.y);
	}
	if (!without.empty()) AsyncLog::InfoF(context, "[terrain] level=%u rooms with no ground to stand on, kept as such:%s", native.level, without.c_str());
	if (!after.empty()) AsyncLog::InfoF(context, "[terrain] level=%u rooms with ground to stand on after all:%s", native.level, after.c_str());
}
// One poll: every room the game keeps streamed has been seen, the one under
// the player stood in.
void Track(const D2RL::PluginContext* context, const Lifecycle& state, uint64_t now) {
	CollisionWorld::World world;
	NativeWorld::Diagnostics read;
	const bool readable = NativeWorld::Read(state.player, state.session, state.level, world, &read);
	LogWorld(context, state, read);
	NativeLevelExits::Layout native;
	if (!NativeEntities::ReadLayout(state.player, false, native)) return;
	ExplorationStore::LoadLevel(context, native);
	for (const auto& room : native.rooms)
		if (room.active) ExplorationStore::Mark(native.level, room.rect.x, room.rect.y);
	const bool located = readable && static_cast<uint32_t>(world.level) == native.level;
	if (located) {
		ExplorationStore::RecordDrawable();
		NoteFloors(context, native, world);
		const int tileX = static_cast<int>(std::floor(world.player.x / LevelExitLayout::SubtilesPerTile));
		const int tileY = static_cast<int>(std::floor(world.player.y / LevelExitLayout::SubtilesPerTile));
		for (const auto& room : native.rooms) {
			const auto& r = room.rect;
			if (tileX < r.x || tileY < r.y || tileX >= r.x + r.width || tileY >= r.y + r.height) continue;
			// The room announcer asks by the collision grid origin, the memory keeps the
			// logical rect: once per level, check that they are the same tile.
			const int index = world.RoomAt(static_cast<int>(world.player.x), static_cast<int>(world.player.y));
			if (index >= 0 && g_checkedLevel != native.level) {
				const auto& grid = world.rooms[static_cast<size_t>(index)];
				g_checkedLevel = native.level;
				if (grid.x != r.x * LevelExitLayout::SubtilesPerTile || grid.y != r.y * LevelExitLayout::SubtilesPerTile)
					AsyncLog::WarnF(context, "[terrain] level=%u collision grid origin %d,%d is not the room rect origin %d,%d tiles",
						native.level, grid.x, grid.y, r.x, r.y);
			}
			if (ExplorationStore::Visit(native.level, r.x, r.y))
				AsyncLog::InfoF(context, "[terrain] visited room=%d,%d level=%u visited=%zu", r.x, r.y, native.level,
					ExplorationStore::VisitedCount(native.level));
			break;
		}
	}
	if (now >= g_nextSave) { ExplorationStore::SaveAll(context); g_nextSave = now + SaveIntervalMs; }
	const size_t explored = ExplorationStore::Count(native.level);
	const size_t step = std::max<size_t>(1, native.rooms.size() * LogGrowthPercent / 100);
	if (native.level == g_loggedLevel && explored < g_loggedRooms + step) return;
	g_loggedLevel = native.level;
	g_loggedRooms = explored;
	AsyncLog::InfoF(context, "[terrain] explored rooms=%zu/%zu level=%u", explored,
		native.rooms.size(), native.level);
}
ForgetQuestion::Standing StandingNow(const Lifecycle& state, bool playing) {
	return {.plays = playing && !PlayScreen::Loading(), .dead = BodyState::Now().body == BodyState::Body::Down, .level = state.level,
		.turns = state.Turns(), .panels = PanelState::OpenPanels()};
}
int VirtualKey(D2RL::Input::Modifier modifier) {
	using D2RL::Input::Modifier;
	return modifier == Modifier::Shift ? VK_SHIFT : modifier == Modifier::Control ? VK_CONTROL : modifier == Modifier::Alt ? VK_MENU : 0;
}
// The level's seen and visited rooms, here and on disk, for a
// player who farms it (a tester, 2026-11-21); its exits and waypoints stay known.
void Forget(const D2RL::PluginContext* context, const Lifecycle& state) {
	const auto& strings = Strings::Current();
	const auto level = static_cast<uint32_t>(state.level);
	const std::string name = LevelName(level, strings);
	char phrase[256]{};
	std::vector<NativeRooms::Room> charted;
	NativeLevelExits::Layout native;
	if (NativeEntities::ReadLayout(state.player, true, native) && native.level == level) {
		std::vector<NativeRooms::Room> rooms;
		rooms.reserve(native.rooms.size());
		for (const auto& room : native.rooms)
			rooms.push_back({room.rect.x, room.rect.y, room.rect.width, room.rect.height, NativeRooms::Identity(room.rect.x, room.rect.y)});
		if (auto drawn = NativeAutomap::RevealedRooms(rooms)) charted = std::move(*drawn);
	}
	const size_t hidden = ExplorationStore::Forget(level, charted);
	KnownGroundService::Forget(state.level);
	g_loggedLevel = 0;
	AsyncLog::InfoF(context, "[terrain] level=%u exploration forgotten by the player, automap rooms hidden=%zu", level, hidden);
	std::snprintf(phrase, sizeof phrase, strings.exploreForgotten, name.c_str());
	ScreenReader::Speak(phrase, true);
}
// Every update, and with `press` in the one that has one.
void TickForget(const D2RL::PluginContext* context, const Lifecycle& state, bool playing, const std::optional<ForgetPress>& press) {
	const auto standing = press || g_forget.Stands() ? StandingNow(state, playing) : ForgetQuestion::Standing{};
	const auto& pressed = InputDirection::LastPresses();
	const auto down = [](int key) { return GameWindow::KeyDown(key); };
	if (const char* why = g_forget.Look(standing, {.keys = pressed.keys, .pad = pressed.pad, .shift = down(VK_SHIFT), .control = down(VK_CONTROL),
		.alt = down(VK_MENU), .asks = press.has_value()}, g_forget.With().key && down(g_forget.With().key)))
		AsyncLog::InfoF(context, "[terrain] the question about forgetting is over: %s", why);
	if (!press || !playing) return;
	switch (g_forget.Press(standing, {static_cast<int>(press->key), VirtualKey(press->modifier)}, press->repeat, GetTickCount64())) {
	case ForgetQuestion::Question::Heard::Nothing: break; // what the press before said stands
	case ForgetQuestion::Question::Heard::Ask: {
		const auto& strings = Strings::Current();
		char phrase[256]{};
		std::snprintf(phrase, sizeof phrase, strings.exploreForgetAsk, LevelName(static_cast<uint32_t>(state.level), strings).c_str());
		ScreenReader::Speak(phrase, true);
		break;
	}
	case ForgetQuestion::Question::Heard::Forget: Forget(context, state); break;
	}
}
auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg.empty() || arg == "read") g_asked = true;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
auto Action(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void*) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) return D2RL::Input::ActionResult::Ignored;
	g_asked = true;
	return D2RL::Input::ActionResult::Handled;
}
auto ForgetAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void*) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) return D2RL::Input::ActionResult::Ignored;
	if (TypingGuard::Takes(event->binding.modifier)) return D2RL::Input::ActionResult::Ignored;
	g_forgetAsked = ForgetPress{static_cast<uint32_t>(event->binding.key), event->binding.modifier, InputActions::Repeats()};
	return D2RL::Input::ActionResult::Handled;
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	g_supported = NativeWorld::Initialize(context) && NativeEntities::Initialize(context);
	PlaceDiscovery::Start(context);
	// Next to the plugin, like the code dump and the sounds: `d2r-access\explored`.
	if (context->pluginDirectory != nullptr) {
		g_directory = TestMode::DataFolder(context->pluginDirectory) / "explored";
		ExplorationStore::Start(g_directory);
	}
	(void)context->RegisterConsoleCommand("access-terrain", Console,
		"Terrain overview: how far the level reaches and what is unexplored. Ctrl+O, or BACK+B on the pad.");
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		// Keyboard equivalent of BACK+B.
		const auto action = Registration(ServiceKeys::TerrainOverview, Action);
		D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
		if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
		const auto forget = Registration(ServiceKeys::ForgetExploration, ForgetAction);
		handle = D2RL::Input::InvalidHandle;
		if (InputActions::Register(g_input, context, &forget, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
	}
	if (!GameSession::Subscribe("terrain", GameSession::Places, OnSession)) return false;
	AsyncLog::InfoF(context, "[terrain] supported=%u store=%s", g_supported ? 1u : 0u,
		g_directory.string().c_str());
	return g_supported;
}

void Tick(const D2RL::PluginContext* context, bool) {
	// Both sources are consumed every tick so a latched gesture cannot fire late.
	const bool asked = g_asked.exchange(false);
	const bool clicked = InputDirection::TakeBackWith(InputDirection::FaceButton::B);
	const bool requested = asked || clicked;
	const auto forget = g_forgetAsked.exchange(std::nullopt);
	if (!g_supported) {
		if (requested) ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
		return;
	}
	const uint64_t now = GetTickCount64();
	const Lifecycle state = GameSession::Now();
	const bool playing = state.ready && Playing();
	// An asked-for readout answers even while the UI reader is talking.
	if (requested && playing) {
		Overview(context, state);
	}
	TickForget(context, state, playing, forget);
	if (!playing) return;
	if (now - g_nextPoll < PollMs) return;
	g_nextPoll = now;
	Track(context, state, now);
}

void Unregister() {
	GameSession::Unsubscribe(OnSession);
	if (g_input) for (const auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	ExplorationStore::Shutdown(g_context);
	PlaceDiscovery::NewGame();
	PlaceDiscovery::Start(nullptr);
	g_asked = false;
	g_forgetAsked = std::nullopt;
	g_forget.Drop();
	g_supported = false;
	g_nextPoll = 0;
	g_nextSave = 0;
	g_loggedLevel = 0;
	g_loggedRooms = 0;
	g_warnedLevel = 0;
	g_input = nullptr; g_context = nullptr;
}
}
