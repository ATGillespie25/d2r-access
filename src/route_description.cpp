#include "route_description.h"

#include "area_description.h"
#include "async_log.h"
#include "border_crossing.h"
#include "game_session.h"
#include "input_actions.h"
#include "input_direction.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "level_route.h"
#include "movement_service.h"
#include "play_reach.h"
#include "play_scene.h"
#include "play_screen.h"
#include "route_legs.h"
#include "screen_reader.h"
#include "service_keys.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "tutorial_service.h"
#include "walk_leg.h"
#include "zone_transitions.h"

#include <atomic>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::RouteDescription {
namespace {
using EntityModel::Entity;
using LevelRoute::Area;
using LevelRoute::Ground;

std::atomic<bool> g_asked{false};
const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
D2RL::Input::ActionHandle g_action = D2RL::Input::InvalidHandle;

// controllersettings.json primaryTargetingData.RoomTile.targetAcquisitionDistance: the pad's A takes a
// stair, a warp tile, from within this many subtiles of it, from any side (docs/controller-targeting.md).
constexpr double StairTakeUnits = 4;
// A way to a stair ends on cells wholly within that reach: their centres half a diagonal nearer.
constexpr double StairEndCellUnits = StairTakeUnits - std::numbers::sqrt2 / 2;

int Cell(double coordinate) { return static_cast<int>(std::lround(coordinate)); }

// A stair or a cave mouth: an exit the game takes with its own command once within StairTakeUnits,
// not an area border walked across, nor an object with a footprint, a pad or a doorway.
// The Flayer Dungeon's stairs have walls on three sides (a tester, 2026-10-25).
bool Stair(const Entity& entity) {
	return entity.kind == EntityModel::Kind::Exit && !ZoneTransitions::Crosses(entity) && !entity.footprint.width
		&& !entity.footprint.height && !entity.padClass && !entity.doorway && !entity.mapLandmark;
}

// Where a way to `target` may end, the best first: the cells walked to from the thing itself, so on its side of
// any wall, and failing those any cell a walk counts as there. An edge and a room are reached anywhere on them.
std::vector<Area> Ends(const Play::Lifecycle& state, const Entity& target, const std::optional<Area>& border) {
	if (border) return {*border};
	const auto goal = LevelMemory::GoalOf(state, target);
	if (!goal) return {};
	const Area& any = *goal;
	if (target.kind == EntityModel::Kind::Room || Play::UsedFrom(target)) return {any}; // the game says itself from where an object is used
	std::vector<Area> ends;
	const int margin = (any.maxX - any.minX) / 2;
	if (Stair(target)) ends.push_back(Area::Around(target.position, margin, StairEndCellUnits));
	ends.push_back(Area::Around(target.position, margin));
	ends.push_back(any);
	return ends;
}

struct Way {
	LevelRoute::Way way; // no path: none, or `here`
	Area end;
	bool here = false, doors = false;
};
// A walk goes round shut doors; one that has to be opened on the way is told only when there is no way without.
Way Find(const LevelRoute::Memory& memory, const CollisionWorld::World& world, const std::vector<Area>& ends) {
	for (const auto& end : ends) {
		if (LevelRoute::Arrival(memory, end).Contains(Cell(world.player.x), Cell(world.player.y))) return {{}, end, true};
		for (const bool doors : {false, true}) {
			// A plan of its own: the one the walks share is kept for a walk under way.
			LevelRoute::Plan plan;
			if (auto way = plan.From(memory, world.player, end, world.bodyPattern, doors); !way.path.empty()) return {std::move(way), end, false, doors};
		}
	}
	return {};
}

std::vector<RouteLegs::Leg> Legs(const LevelRoute::Memory& memory, const CollisionWorld::World& world, const Way& found) {
	std::vector<size_t> doors;
	for (size_t i = 0; i < found.way.path.size(); ++i)
		if (memory.At(Cell(found.way.path[i].x), Cell(found.way.path[i].y)) == Ground::Door) doors.push_back(i);
	const auto crossable = [&](int x, int y) {
		const auto ground = memory.At(x, y);
		return ground == Ground::Open || (found.doors && ground == Ground::Door) || (found.way.guess && ground == Ground::Unseen);
	};
	// A leg crosses only ground the way may cross with the whole body on it: one
	// cut across a door frame's corner walks into the wall.
	const auto passable = [&](int x, int y) {
		if (!crossable(x, y)) return false;
		for (int dy = -1; dy <= 1; ++dy)
			for (int dx = -1; dx <= 1; ++dx)
				if (CollisionWorld::InBody(world.bodyPattern, dx, dy) && !crossable(x + dx, y + dy)) return false;
		return true;
	};
	const LevelRoute::Arrival arrival(memory, found.end);
	const RouteLegs::End end{found.end.minX, found.end.minY, found.end.maxX, found.end.maxY,
		[&arrival](int x, int y) { return arrival.Contains(x, y); }};
	return RouteLegs::Describe(world.player, found.way.path, doors, passable, SpokenDirection::CurrentStyle(), &end, RouteLegs::MinLegUnits, crossable);
}

void Answer(const Play::Lifecycle& state) {
	const auto& strings = Strings::Current();
	Play::Scene scene;
	if (!Play::Look(state, scene, false, true)) {
		AsyncLog::Info(g_context, "[route] world unreadable");
		ScreenReader::Speak(strings.worldUnread, true);
		return;
	}
	const auto* chosen = Play::TargetNow(state, scene);
	if (!chosen) { ScreenReader::Speak(strings.targetMissing, true); return; }
	if (Play::SayAbsent(*chosen)) return;
	const Entity target = chosen->entity;
	TutorialService::Routed(target);

	// The world a walk there plans on. One under way keeps what it was begun with.
	if (!Play::Look(state, scene, false, false, Play::Errand{&target, &target, false, !MovementService::Underway()})) {
		ScreenReader::Speak(strings.worldUnread, true);
		return;
	}
	Entity heading = target;
	std::optional<Area> border;
	if (ZoneTransitions::Crosses(heading)) border = BorderCrossing::Place(state.player, state.session, state.level, scene.world, heading);
	if (WalkLeg::NoWay(state, scene, heading, Play::UseReach + Play::HalfFootprint(heading), border)) {
		// Where only teleport pads get to it, the walk goes to the first of them.
		const auto pad = WalkLeg::FirstPad(state, scene, heading);
		if (!pad) { KnownGroundService::SayNoWay(state, scene.world, heading, border); return; }
		heading = *pad;
		border.reset();
	}
	const auto* memory = LevelMemory::Remember(state, scene.world);
	if (!memory) {
		AsyncLog::InfoF(g_context, "[route] no map kept of level %d", state.level);
		ScreenReader::Speak(strings.worldUnread, true);
		return;
	}
	const auto found = Find(*memory, scene.world, Ends(state, heading, border));
	const std::string name = Play::NameOf(heading);
	if (found.here) {
		const auto text = Play::Format(strings.surveyBearing, name.c_str(), strings.scanAdjacent);
		AsyncLog::InfoF(g_context, "[route] at=%.0f,%.0f -> %s", scene.world.player.x, scene.world.player.y, text.c_str());
		ScreenReader::Speak(text, true);
		return;
	}
	const auto legs = found.way.path.empty() ? std::vector<RouteLegs::Leg>{} : Legs(*memory, scene.world, found);
	if (legs.empty()) { KnownGroundService::SayNoWay(state, scene.world, heading, border); return; }
	const auto text = RouteLegs::Speak(name, legs, found.way.guess, strings);
	AsyncLog::InfoF(g_context, "[route] from=%.0f,%.0f to=%.0f,%.0f cells=%zu doors=%u legs=%zu guess=%u -> %s", scene.world.player.x,
		scene.world.player.y, heading.position.x, heading.position.y, found.way.path.size(), found.doors ? 1u : 0u, legs.size(),
		found.way.guess ? 1u : 0u, text.c_str());
	ScreenReader::Speak(text, true);
}

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	if (command->args && command->argsLength) return D2RL::ConsoleCommandResult::InvalidArguments;
	g_asked = true;
	return D2RL::ConsoleCommandResult::Handled;
}
auto Action(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void*) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize) || event->kind != D2RL::Input::ActionEventKind::Pressed)
		return D2RL::Input::ActionResult::Ignored;
	g_asked = true;
	return D2RL::Input::ActionResult::Handled;
}
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	if (!context) return;
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success && D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		const auto action = Registration(ServiceKeys::RouteDescribe, Action, nullptr);
		if (InputActions::Register(g_input, context, &action, &g_action) != D2RL::Input::Result::Success) {
			g_action = D2RL::Input::InvalidHandle;
			AsyncLog::Warn(context, "[route] The key could not be registered.");
		}
	}
	(void)context->RegisterConsoleCommand("access-route", Console, "Says the way to the current target, as Ctrl+E does.");
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_context) return;
	const bool asked = g_asked.exchange(false);
	const auto stick = InputDirection::TakeBackWithRightStick();
	const bool shoulder = InputDirection::TakeBackWithLb(), button = InputDirection::TakeBackWith(InputDirection::FaceButton::A);
	const auto state = GameSession::Now();
	const bool inPlay = state.ready && PlayScreen::InPlay();
	// Both stay kept from the game, which would act on LB and A.
	if (inPlay && (shoulder || button)) AsyncLog::InfoF(context, "[route] BACK+%s: nothing bound", shoulder ? "LB" : "A");
	if (asked || stick == InputDirection::StickPush::Down) {
		if (inPlay) Answer(state);
		else AsyncLog::InfoF(context, "[route] %s ignored: not in play", asked ? "command" : "BACK+down");
	} else if (stick == InputDirection::StickPush::Up && inPlay) {
		AreaDescription::Speak(context, state.level);
	}
}

void Unregister() {
	if (g_context && g_input && g_action != D2RL::Input::InvalidHandle) (void)InputActions::Unregister(g_input, g_context, g_action);
	g_action = D2RL::Input::InvalidHandle;
	g_input = nullptr;
	g_context = nullptr;
	g_asked = false;
}
}
