#include "route_description.h"

#include "area_description.h"
#include "async_log.h"
#include "border_crossing.h"
#include "input_actions.h"
#include "input_direction.h"
#include "game_session.h"
#include "known_ground_service.h"
#include "level_fixture.h"
#include "level_memory.h"
#include "movement_service.h"
#include "play_scene.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "test_support.h"
#include "tutorial_service.h"
#include "walk_leg.h"
#include "zone_transitions.h"

#include <cmath>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

// The way to the current target, asked for by the key's command, the pad and the console, over a level's kept map.
using namespace D2RAccess;
using namespace LevelFixture;
using EntityModel::Entity;
using CollisionWorld::Position;

namespace {
constexpr uint16_t Wall = 0x0001, Door = 0x0800;
const Position Start{Left + 20.0, Top + 180.0};

Play::Lifecycle game{.ready = true, .player = 42, .session = 1, .level = 1};
Level level;
LevelRoute::Memory memory;
Position player = Start;
bool playing = true, readable = true, kept = true, underway = false;
std::optional<CurrentTarget::Tracked> target;
std::optional<LevelRoute::Area> edge;    // of a border whose crossing is not known
std::optional<Position> crossing;        // where one that is known is walked across
std::optional<Entity> pad;               // the first of a way that takes one
std::vector<bool> begun;                 // for each look at a walk's world, whether the walk was being set out on
std::vector<std::string> speech;
int refused = 0, routed = 0, described = 0;
InputDirection::StickPush stick = InputDirection::StickPush::None;
bool shoulder = false, button = false;
D2RL::ConsoleCommandCallback console = nullptr;

bool RegisterCommand(const D2RL::PluginContext*, const D2RL::ConsoleCommandRegistration* registration) noexcept {
	console = registration->callback;
	return true;
}
auto Query(const D2RL::PluginContext*, D2RL::ServiceId, uint32_t, const void**) noexcept -> D2RL::ServiceQueryResult {
	return D2RL::ServiceQueryResult::Unavailable;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .registerConsoleCommand = RegisterCommand, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

const Strings::Table& English() { return Strings::Current(); }
}

namespace D2RAccess::InputActions {
D2RL::Input::Result Register(const D2RL::InputService*, const D2RL::PluginContext*, const D2RL::Input::ActionRegistration*, D2RL::Input::ActionHandle*) { return D2RL::Input::Result::Success; }
D2RL::Input::Result Unregister(const D2RL::InputService*, const D2RL::PluginContext*, D2RL::Input::ActionHandle) { return D2RL::Input::Result::Success; }
}
namespace D2RAccess::InputDirection {
StickPush TakeBackWithRightStick() { return std::exchange(stick, StickPush::None); }
bool TakeBackWithLb() { return std::exchange(shoulder, false); }
bool TakeBackWith(FaceButton which) { return which == FaceButton::A && std::exchange(button, false); }
}
namespace D2RAccess::PlayScreen { bool InPlay() { return playing; } }
namespace D2RAccess::GameSession { Play::Lifecycle Now() { return game; } }
namespace D2RAccess::MovementService { bool Underway() { return underway; } }
namespace D2RAccess::AreaDescription { void Speak(const D2RL::PluginContext*, int) { ++described; } }
namespace D2RAccess::TutorialService { void Routed(const Entity&) { ++routed; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { speech.emplace_back(text); } }
namespace D2RAccess::ZoneTransitions { bool Crosses(const Entity& entity) { return entity.kind == EntityModel::Kind::Exit && entity.destinationLevel != 0; } }
namespace D2RAccess::BorderCrossing {
std::optional<LevelRoute::Area> Place(uint32_t, uint64_t, int, const CollisionWorld::World&, Entity& entity) {
	if (crossing) entity.position = *crossing;
	return edge;
}
}
namespace D2RAccess::Play {
bool Look(const Lifecycle&, Scene& scene, bool, bool, const std::optional<Errand>& errand) {
	if (errand) begun.push_back(errand->begins);
	if (readable) scene.world = level.Loaded(player, 1);
	return readable;
}
const CurrentTarget::Tracked* TargetNow(const Lifecycle&, const Scene&) { return target ? &*target : nullptr; }
bool SayAbsent(const CurrentTarget::Tracked& tracked, bool) {
	if (tracked.loss == CurrentTarget::Loss::None) return false;
	speech.push_back("Gone, " + tracked.entity.name);
	return true;
}
std::string NameOf(const Entity& entity) { return entity.name; }
}
namespace D2RAccess::LevelMemory {
const LevelRoute::Memory* Remember(const Lifecycle&, const CollisionWorld::World&) { return kept ? &memory : nullptr; }
// As the module has it: a room anywhere in it, a thing from as near as a walk counts as there.
std::optional<LevelRoute::Area> GoalOf(const Lifecycle&, const Entity& entity, const std::optional<LevelRoute::Area>&) {
	if (entity.kind == EntityModel::Kind::Room) {
		for (const auto& room : level.Rooms())
			if (room.id == entity.placeId) return LevelRoute::Area::Of(room);
		return std::nullopt;
	}
	if (const auto cells = Play::UsedFrom(entity)) return LevelRoute::Area::Of(*cells);
	const int within = static_cast<int>(std::ceil(Play::UseReach + Play::HalfFootprint(entity)));
	const int x = static_cast<int>(std::lround(entity.position.x)), y = static_cast<int>(std::lround(entity.position.y));
	return LevelRoute::Area{x - within, y - within, x + within, y + within};
}
}
namespace D2RAccess::WalkLeg {
bool NoWay(const Lifecycle& state, const Scene& scene, const Entity& entity, double, const std::optional<LevelRoute::Area>& border) {
	const auto goal = border ? std::optional(LevelRoute::Area{border->minX, border->minY, border->maxX, border->maxY}) : LevelMemory::GoalOf(state, entity);
	return goal && LevelRoute::Reach(memory, scene.world.player, scene.world.bodyPattern).Within(*goal) == LevelRoute::Reach::Answer::CutOff;
}
std::optional<Entity> FirstPad(const Lifecycle&, const Scene&, const Entity&) { return pad; }
}
namespace D2RAccess::KnownGroundService {
void SayNoWay(const Play::Lifecycle&, const CollisionWorld::World&, const Entity& entity, const std::optional<LevelRoute::Area>&, bool) {
	++refused;
	speech.push_back("No known way, " + entity.name);
}
}

namespace {
void Learn() {
	memory = {};
	Check(memory.Begin(1, 1, level.Rooms()), "fixture: the map begins");
	for (int row = 0; row < Down; ++row)
		for (int column = 0; column < Across; ++column)
			(void)memory.Learn(level.Loaded({Left + column * RoomCells + 5.0, Top + row * RoomCells + 5.0}, 0));
}
void Choose(EntityModel::Kind kind, Position at, const char* name) {
	target.emplace();
	target->entity.kind = kind;
	target->entity.position = at;
	target->entity.name = name;
}
// A level of open ground with `walls` put in it, and nothing else as the last case left it.
void Fresh(void (*walls)(Level&) = [](Level&) {}) {
	level = {};
	walls(level);
	Learn();
	player = Start;
	edge.reset();
	crossing.reset();
	pad.reset();
	target.reset();
	readable = kept = playing = true;
	underway = false;
}
D2RL::ConsoleCommandResult Command(const char* text) {
	D2RL::ConsoleCommandContext command{};
	command.plugin = &context;
	command.args = text;
	command.argsLength = static_cast<uint32_t>(std::strlen(text));
	return console(nullptr, &command, nullptr);
}
// What one press of the key says; exactly one thing, whatever comes of it.
std::string Asked() {
	speech.clear();
	begun.clear();
	Check(Command("") == D2RL::ConsoleCommandResult::Handled, "the command is taken");
	RouteDescription::Tick(&context);
	Check(speech.size() == 1, "a route asked for gets one answer");
	RouteDescription::Tick(&context);
	Check(speech.size() == 1, "and only once");
	return speech.empty() ? std::string{} : speech.front();
}
std::string Underfoot(const char* name) {
	char text[200]{};
	std::snprintf(text, sizeof text, English().surveyBearing, name, English().scanAdjacent);
	return text;
}

void NothingToTell() {
	Fresh();
	Check(Asked() == English().targetMissing, "with no target it says so");
	Choose(EntityModel::Kind::Object, {Left + 120.0, Top + 20.0}, "Chest");
	target->loss = CurrentTarget::Loss::Missing;
	Check(Asked() == "Gone, Chest", "a target that is gone is said to be gone");
	target->loss = CurrentTarget::Loss::None;
	readable = false;
	Check(Asked() == English().worldUnread, "a world that can't be read is no missing way");
	readable = true;
	kept = false;
	Check(Asked() == English().worldUnread, "nor is a level no map is kept of");
	Check(refused == 0, "neither is told as a way that is not there");
}

void TheWay() {
	Fresh();
	routed = 0;
	Choose(EntityModel::Kind::Object, {Left + 20.0, Top + 20.0}, "Chest");
	const auto straight = Asked();
	Check(straight.starts_with("Route to Chest, ") && straight.find("; then ") == std::string::npos, "over open ground the way is one leg");
	Check(routed == 1, "the tutorial hears of it");
	Check(begun == std::vector<bool>{true}, "the ground is what a walk begun now would know");
	underway = true;
	(void)Asked();
	Check(begun == std::vector<bool>{false}, "and a walk under way keeps what it was begun with");

	Fresh([](Level& map) { map.Fill(Left, Top + 100, Left + 159, Top + 102, Wall); });
	Choose(EntityModel::Kind::Object, {Left + 20.0, Top + 20.0}, "Chest");
	const auto round = Asked();
	Check(round.starts_with("Route to Chest, ") && round.find("; then ") != std::string::npos, "round a wall it has a leg for each turn");

	player = {Left + 22.0, Top + 21.0};
	Check(Asked() == Underfoot("Chest"), "at the thing it says that it is right here");
}

void NoWay() {
	Fresh([](Level& map) { map.Fill(Left, Top + 100, Left + Width - 1, Top + 102, Wall); });
	Choose(EntityModel::Kind::Object, {Left + 20.0, Top + 20.0}, "Chest");
	refused = 0;
	Check(Asked() == "No known way, Chest" && refused == 1, "a place shut off is answered as a walk there would be");
	pad.emplace();
	pad->name = "Teleport pad";
	pad->position = {Left + 100.0, Top + 180.0};
	pad->padClass = 192;
	Check(Asked().starts_with("Route to Teleport pad, "), "where only pads get to it, the way is the one to the first pad");
}

void PastADoor() {
	Fresh([](Level& map) {
		map.Fill(Left, Top + 100, Left + Width - 1, Top + 102, Wall);
		map.Fill(Left + 19, Top + 100, Left + 21, Top + 102, Door);
	});
	Choose(EntityModel::Kind::Object, {Left + 20.0, Top + 20.0}, "Chest");
	Check(Asked().find(std::string("; then ") + English().routeDoor + "; then ") != std::string::npos, "a shut door that is the only way is a leg to open");
	level.Fill(Left + 60, Top + 100, Left + 65, Top + 102, 0);
	Learn();
	Check(Asked().find(English().routeDoor) == std::string::npos, "with a way round, the one a walk takes is told");
}

// The Flayer Dungeon's stairs, and the Stony Tomb's (testers, 2026-10-20 and 25): no place for the body beside them.
void StairInAWall() {
	Fresh([](Level& map) { map.Fill(Left, Top, Left + Width - 1, Top + 20, Wall); });
	Choose(EntityModel::Kind::Exit, {Left + 100.0, Top + 20.0}, "stairs down");
	Check(Asked().starts_with("Route to stairs down, "), "stairs set in a wall have a way to them");
}

// The user, 2026-10-14: a route to the unexplored room next door did not work, its middle being wall.
void RoomWithAWalledMiddle() {
	Fresh([](Level& map) {
		const auto bounds = NativeRooms::Subtiles(map.Rooms()[Across]);
		map.Fill(bounds.minX + 10, bounds.minY + 10, bounds.maxX - 11, bounds.maxY - 11, Wall);
	});
	const auto room = level.Rooms()[Across];
	Choose(EntityModel::Kind::Room, {Left + 20.0, Top + 60.0}, "unexplored area");
	target->entity.placeId = room.id;
	Check(Asked().starts_with("Route to unexplored area, 101 units"), "the way to a room ends at its first step inside");
	player = {Left + 2.0, Top + 78.0};
	Check(Asked() == Underfoot("unexplored area"), "anywhere in the room is there");
}

void Borders() {
	// The shared edge runs along the level's top; its middle is wall, the gap far to the right.
	Fresh([](Level& map) {
		map.Fill(Left, Top, Left + Width - 1, Top + 2, Wall);
		map.Fill(Left + 180, Top, Left + 185, Top + 2, 0);
	});
	Choose(EntityModel::Kind::Exit, {Left + 100.0, Top + 0.0}, "Rocky Waste");
	target->entity.destinationLevel = 41;
	edge = LevelRoute::Area{Left - 3, Top - 3, Left + Width + 2, Top + 3};
	Check(Asked().starts_with("Route to Rocky Waste, "), "a border with no crossing known is led to anywhere along its edge");
	edge.reset();
	crossing = Position{Left + 182.0, Top + 1.0};
	const auto across = Asked();
	Check(across.starts_with("Route to Rocky Waste, ") && across.find("right") != std::string::npos, "a known crossing is led to where it is walked across");
}

void Chords() {
	Fresh();
	Choose(EntityModel::Kind::Object, {Left + 20.0, Top + 20.0}, "Chest");
	speech.clear();
	stick = InputDirection::StickPush::Down;
	RouteDescription::Tick(&context);
	Check(speech.size() == 1 && speech.back().starts_with("Route to Chest, "), "BACK and the right stick down asks for it");
	stick = InputDirection::StickPush::Up;
	RouteDescription::Tick(&context);
	Check(described == 1 && speech.size() == 1, "and up for the area's description");
	shoulder = button = true;
	RouteDescription::Tick(&context);
	Check(!shoulder && !button && speech.size() == 1, "BACK with LB and with A are taken, and do nothing");
	playing = false;
	stick = InputDirection::StickPush::Down;
	Check(Command("") == D2RL::ConsoleCommandResult::Handled, "fixture: asked for in a menu");
	RouteDescription::Tick(&context);
	playing = true;
	RouteDescription::Tick(&context);
	Check(speech.size() == 1, "what is asked in a menu is the menu's, and is not answered later");
	Check(Command("clear") == D2RL::ConsoleCommandResult::InvalidArguments, "the command takes no words");
}
}

int main() {
	Strings::Select(Strings::Language::enUS);
	EntityModel::SetYards(false); // the lengths below are in units
	RouteDescription::Register(&context);
	NothingToTell();
	TheWay();
	NoWay();
	PastADoor();
	StairInAWall();
	RoomWithAWalledMiddle();
	Borders();
	Chords();
	RouteDescription::Unregister();
	Passed();
}
