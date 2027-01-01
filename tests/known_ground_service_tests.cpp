#include "known_ground_service.h"
#include "game_session.h"

#include "body_state.h"
#include "corpse_memory.h"
#include "crossing_memory.h"
#include "jump_service.h"
#include "keyboard_service.h"
#include "known_ground.h"
#include "level_fixture.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "native_actions.h"
#include "native_drlg.h"
#include "native_entities.h"
#include "native_level_areas.h"
#include "native_rooms.h"
#include "native_world.h"
#include "navigation_grid.h"
#include "news_stand_in.h"
#include "play_reach.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "terrain_service.h"
#include "test_support.h"
#include "zone_transitions.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

// Walks held to known ground through the live glue: the real service and the real level memory, over a
// level in memory in place of the game.
using namespace D2RAccess;
using namespace LevelFixture;
using EntityModel::Entity;
using LevelRoute::Ground;
using Play::Errand;
using CollisionWorld::Position;
using CollisionWorld::World;

namespace {
constexpr uint16_t Wall = 0x0001;
constexpr uint32_t Me = 42, Raine = 60;
constexpr int Wilds = 2, Town = 1, Gate = 26; // Levels.txt: the Blood Moor, the camp, the Monastery Gate

Play::Lifecycle play{true, Me, 1, 0, Wilds, 0, 0};
bool playing = true, roomsReadable = true, recordReadable = true;
Position standing;
std::vector<NativeRooms::Room> levelRooms = Level{}.Rooms(), explored;
std::vector<NativeRooms::Room> visited; // stood in, as the level's record has it
std::vector<CorpseMemory::Owner> roster;
std::vector<Entity> loadedPlayers, things;
Level level;             // as the game has it, for what reads the world afresh
std::string said;
std::vector<MapSurvey::Landmark> places; // what H goes through
uint64_t suggested = 0;
}

namespace D2RAccess::GameSession { Play::Lifecycle Now() { return play; } }
namespace D2RAccess::KeyboardService {
bool Playing() { return playing; }
}
namespace D2RAccess::NativeActions {
MoveState ReadMoveState() { return {true, 1, 0, static_cast<uint32_t>(standing.x) << 16, static_cast<uint32_t>(standing.y) << 16}; }
}
namespace D2RAccess::NativeWorld {
uintptr_t PlayerRoom() noexcept { return 1; }
bool Read(uint32_t, uint64_t session, int id, World& world, Diagnostics*) {
	world = level.Loaded(standing, Down);
	world.session = session;
	world.level = id;
	return true;
}
}
namespace D2RAccess::News { void Heard(Kind, const std::string& text) { said = text; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { said = text; } }
namespace D2RAccess::Play {
std::string NameOf(const Entity& entity) { return entity.name; }
std::string Describe(const World&, const Entity& entity, int) { return entity.name + " there"; }
}
namespace D2RAccess::MapSurveyService { std::string Worded(const MapSurvey::Landmark& landmark, bool) { return landmark.entity.name; } }
namespace D2RAccess::JumpService {
bool Unexplored(const Play::Lifecycle& state, std::vector<MapSurvey::Landmark>& found, KnownGround::Ids& enterable) {
	World world;
	(void)NativeWorld::Read(state.player, state.session, state.level, world);
	found = places;
	std::erase_if(found, [](const auto& place) {
		return std::any_of(explored.begin(), explored.end(), [&](const auto& room) { return room.id == place.entity.placeId; }); });
	enterable = KnownGroundService::Enterable(state, world).value_or(KnownGround::Ids{});
	return true;
}
void Suggest(const Play::Lifecycle&, uint64_t room) { suggested = room; }
}
namespace D2RAccess::NativeRooms {
Bounds Subtiles(const Room& room) { return {room.tileX * 5, room.tileY * 5, (room.tileX + room.tileWidth) * 5, (room.tileY + room.tileHeight) * 5}; }
bool Contains(const Bounds& bounds, int x, int y) { return x >= bounds.minX && x < bounds.maxX && y >= bounds.minY && y < bounds.maxY; }
uint64_t Identity(int tileX, int tileY) { return (static_cast<uint64_t>(tileX) << 16 | static_cast<uint64_t>(tileY)) + 1; }
bool Read(uintptr_t, std::vector<Room>& rooms, int) {
	rooms.clear();
	if (roomsReadable) rooms = levelRooms;
	return roomsReadable;
}
size_t Containing(const std::vector<Room>& rooms, Position subtile) {
	for (size_t i = 0; i < rooms.size(); ++i)
		if (Contains(Subtiles(rooms[i]), static_cast<int>(subtile.x), static_cast<int>(subtile.y))) return i;
	return None;
}
}
namespace D2RAccess::NativeEntities {
bool ReadRosterCorpses(uint32_t, std::vector<CorpseMemory::Owner>& owners) { owners = roster; return true; }
bool Read(uint32_t, uint64_t, std::vector<Entity>& output, const Reach&) { output = things; return true; }
bool ReadPlayersHere(uint32_t, int, std::vector<Entity>& players) { players = loadedPlayers; return true; }
}
namespace D2RAccess::TerrainService {
OwnGround OwnExploredRooms(int, const std::vector<NativeRooms::Room>&, Position) { return {explored, recordReadable}; }
std::vector<NativeRooms::Room> VisitedRooms(int, const std::vector<NativeRooms::Room>&) { return visited; }
}
namespace D2RAccess::NativeDrlg { bool Available() { return false; } }
namespace D2RAccess::NativeLevelAreas { bool Read(uintptr_t, std::vector<Area>&) { return false; } }
namespace D2RAccess::ZoneTransitions { bool Crosses(const Entity& entity) { return entity.destinationLevel != 0; } }

namespace {
Position Middle(int column, int row) { return {Left + column * RoomCells + RoomCells / 2.0, Top + row * RoomCells + RoomCells / 2.0}; }
const NativeRooms::Room& RoomAt(int column, int row) { return levelRooms[static_cast<size_t>(row) * Across + column]; }
Entity Thing(Position at, EntityModel::Kind kind = EntityModel::Kind::Exit) {
	Entity entity;
	entity.id = 5;
	entity.kind = kind;
	entity.position = at;
	return entity;
}
// In the first room, with the one right of it and the one below on screen.
const Position Start = Middle(0, 0);
// A new game on a level of open ground, with these rooms explored.
void NewGame(std::initializer_list<std::pair<int, int>> known) {
	++play.session;
	play.level = Wilds;
	roomsReadable = recordReadable = true;
	roster.clear();
	loadedPlayers.clear();
	things.clear();
	explored.clear();
	level = {};
	places.clear();
	suggested = 0;
	standing = Start;
	for (const auto& [column, row] : known) explored.push_back(RoomAt(column, row));
	KnownGroundService::SetWalksUnseen(false);
}
World Loaded(const Level& ground, Position player, int reach = Down) {
	World world = ground.Loaded(player, reach);
	world.session = play.session;
	world.level = play.level;
	return world;
}
// The same cells and no stamp: nothing was taken out of the world.
bool Untouched(const World& world, const World& before) {
	return !world.view && std::equal(world.rooms.begin(), world.rooms.end(), before.rooms.begin(), before.rooms.end(),
		[](const auto& a, const auto& b) { return a.cells == b.cells; });
}
void ExitPastUnknownGround() {
	NewGame({});
	const Entity exit = Thing(Middle(4, 0));
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Check(world.view != 0, "a walk is limited");
	Check(LevelMemory::CutOff(play, world, exit), "an exit past unknown ground is refused");
	const auto* view = LevelMemory::Remember(play, world);
	Check(view && LevelMemory::PlanWay(*view, Start, exit.position, 1, 1).path.empty(), "and no way is planned to it");
	const World raw = Loaded(level, Start);
	Check(!LevelMemory::CutOff(play, raw, exit), "the scanner, which asks of the world as read, still has it as one that can be got to");

	// The two rooms between are explored: it is walked to, as straight as ever.
	explored = {RoomAt(2, 0), RoomAt(3, 0)};
	World later = Loaded(level, Start);
	KnownGroundService::Limit(play, later, Errand{&exit, &exit, false, true});
	Check(later.view != 0 && !LevelMemory::CutOff(play, later, exit), "once the rooms between are known it is not refused");
	const auto way = LevelMemory::PlanWay(*LevelMemory::Remember(play, later), Start, exit.position, 1, 1);
	Check(!way.path.empty() && !way.guess, "and a way is planned to it");
	for (const auto& cell : way.path)
		Check(cell.y < Top + RoomCells * 2 && LevelMemory::Remember(play, later)->At(static_cast<int>(cell.x), static_cast<int>(cell.y)) == Ground::Open,
			"over known ground alone");
}

void NothingMaskedIsLearnt() {
	NewGame({});
	const Entity exit = Thing(Middle(4, 0));
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Check(world.view != 0, "fixture: the walk is limited");
	const auto hidden = Middle(3, 0);
	const int x = static_cast<int>(hidden.x), y = static_cast<int>(hidden.y);
	Check(world.Cell(x, y) == CollisionWorld::State::Unknown, "fixture: a room not known is masked");
	// Everything a walk, the scanner or a described route asks about a world, asked with the masked one.
	(void)LevelMemory::Remember(play, world);
	(void)LevelMemory::Reached(play, world);
	(void)LevelMemory::PadReached(play, world);
	(void)LevelMemory::CutOff(world, {&exit});
	(void)LevelMemory::Detours(world, {&exit}, true);
	(void)LevelMemory::DetourBack(world, 3, {});
	(void)LevelMemory::PadSteps(world, {&exit});
	(void)LevelMemory::NoteRefusal(world, {Start.x + 5, Start.y}, 1);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit});
	// The rooms have been freed since, all but the player's: what the map has of them is what it learnt then.
	const auto* map = LevelMemory::Remember(play, Loaded(level, Start, 0));
	Check(map && map->Revision() < (uint64_t{1} << 63), "a world as read gets the level's own map");
	for (int row = 0; row < Down; ++row)
		for (int column = 0; column < Across; ++column) {
			const auto at = Middle(column, row);
			Check(map->At(static_cast<int>(at.x), static_cast<int>(at.y)) == Ground::Open, "every room of it is as the game loaded it, and none was learnt shut");
		}
}

void FreeWalks() {
	const Entity exit = Thing(Middle(4, 0));
	const auto free = [&](const char* what, bool retreat = false) {
		const World before = Loaded(level, Start);
		World world = before;
		KnownGroundService::Limit(play, world, Errand{&exit, &exit, retreat, true});
		Check(Untouched(world, before), what);
		Check(!LevelMemory::CutOff(play, world, exit), "and the walk is not refused");
	};
	NewGame({});
	KnownGroundService::SetWalksUnseen(true);
	free("with walk-unseen on the world is as before");
	const auto* map = LevelMemory::Remember(play, Loaded(level, Start));
	const auto way = LevelMemory::PlanWay(*map, Start, exit.position, 1, 1);
	Check(!way.path.empty() && way.path.size() == LevelRoute::Plan().From(*map, Start, exit.position, 1, 1).path.size(), "and the way is the one there was");

	// What cannot be read leaves the walk as it was before there was a limit: it is never refused for that.
	NewGame({});
	recordReadable = false;
	free("with the explored rooms unread a walk is free");
	recordReadable = true;
	World limited = Loaded(level, Start);
	KnownGroundService::Limit(play, limited, Errand{&exit, &exit, false, true});
	Check(limited.view != 0, "and limited again once they are read");
	NewGame({});
	roomsReadable = false;
	free("with the level's rooms unread a walk is free");
	NewGame({});
	World outside = Loaded(level, Start);
	outside.player = {Left - 100.0, Top - 100.0};
	const World before = outside;
	KnownGroundService::Limit(play, outside, Errand{&exit, &exit, false, true});
	Check(Untouched(outside, before), "with the player in none of the rooms a walk is free");

	NewGame({});
	free("a retreat is free", true);
	NewGame({});
	play.level = Town;
	free("a town is known whole");
	NewGame({});
	play.level = Gate;
	free("so is a strip only passed through, such as the Monastery Gate");
	NewGame({});
	explored = levelRooms;
	free("with every room known there is nothing to take out");
}

void ReadHalfway() {
	const Entity exit = Thing(Middle(4, 0));
	const auto look = [&](bool begins) {
		World world = Loaded(level, Start);
		KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, begins});
		return world.view != 0;
	};
	NewGame({});
	recordReadable = false;
	Check(!look(true), "fixture: just come into a level, the walk begins free");
	recordReadable = true;
	Check(!look(false) && !look(false), "a walk begun free is not stopped when the record comes in");
	Check(look(true), "the next one is held to known ground, on the record as it is now");
	recordReadable = false;
	Check(look(false), "what was read a moment ago still holds");
	recordReadable = true;
	Check(look(false), "and it stays limited");
	recordReadable = false;
	(void)look(true);
	++play.level;
	recordReadable = true;
	Check(look(false), "on another level it is judged again");
}

void TwoOpenings() {
	// The nearest opening of the border lies past unknown ground, the other on ground explored.
	NewGame({{0, 1}, {0, 2}, {0, 3}});
	Entity exit = Thing(Middle(4, 4));
	exit.destinationLevel = 3;
	const Position nearest = Middle(2, 1), other = Middle(0, 3);
	CrossingMemory::Note(play.session, play.level, {{nearest, 3}, {other, 3}});
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Entity at = exit;
	at.position = nearest;
	Check(world.view && LevelMemory::CutOff(play, world, at), "the nearest opening is cut off");
	at.position = other;
	Check(!LevelMemory::CutOff(play, world, at), "the other is not, for BorderCrossing::Place to take");
	const Position third = Middle(1, 3);
	CrossingMemory::Note(play.session, play.level, {{third, 3}});
	World later = Loaded(level, Start);
	KnownGroundService::Limit(play, later, Errand{&exit, &exit, false, true});
	at.position = third;
	Check(!LevelMemory::CutOff(play, later, at), "every opening's own room counts as known, not the nearest one's alone");
}

void TowardAPlayer() {
	NewGame({});
	level.Fill(Left + 2 * RoomCells + 5, Top, Left + 2 * RoomCells + 5, Top + Height - 1, Wall);
	const Entity friendly = Thing(Middle(4, 0), EntityModel::Kind::Player);
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&friendly, &friendly, false, true});
	const auto* view = LevelMemory::Remember(play, world);
	Check(world.view != 0 && view, "a walk to a player goes by a view as well");
	const auto way = LevelMemory::PlanWay(*view, Start, friendly.position, 1, 1);
	Check(!LevelMemory::CutOff(play, world, friendly) && !way.path.empty() && way.guess, "it heads through ground not known, whatever closes it");
	const Entity pad = Thing(Middle(1, 0), EntityModel::Kind::Object);
	World leg = Loaded(level, Start);
	KnownGroundService::Limit(play, leg, Errand{&pad, &friendly});
	const auto at = Middle(3, 0);
	Check(LevelMemory::Remember(play, leg)->At(static_cast<int>(at.x), static_cast<int>(at.y)) == Ground::Unseen, "so does the walk to a pad on the way to one");
}

MapSurvey::Landmark Unexplored(int column, int row) {
	MapSurvey::Landmark place;
	place.entity = Thing(Middle(column, row), EntityModel::Kind::Room);
	place.entity.placeId = RoomAt(column, row).id;
	place.entity.name = "unexplored " + std::to_string(column) + "," + std::to_string(row);
	return place;
}
// Every unexplored place, as H would list it.
void ListEverywhere() {
	places.clear();
	for (int row = 0; row < Down; ++row)
		for (int column = 0; column < Across; ++column)
			if (column || row) places.push_back(Unexplored(column, row));
}
// What is said when a walk to `target` finds no way, as MovementService asks for it.
std::string Refused(const Entity& target, bool retreat = false) {
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&target, &target, retreat, true});
	said.clear();
	suggested = 0;
	KnownGroundService::SayNoWay(play, world, target, std::nullopt);
	return said;
}

void NoWayAndWhereToLook() {
	NewGame({});
	ListEverywhere();
	Entity exit = Thing(Middle(4, 0));
	exit.name = "Den";
	// On screen: the first room, the one right of it and the one below. To be entered: those and the ones beside them.
	Check(Refused(exit) == "No known way, Den. unexplored 2,0", "the unexplored place to enter nearest the target follows");
	Check(suggested == RoomAt(2, 0).id, "and is what the next H names");
	std::erase_if(places, [](const auto& place) { return place.entity.placeId == RoomAt(2, 0).id; });
	Check(Refused(exit) == "No known way, Den. unexplored 1,0", "one that H does not list is not named");
	places.clear();
	Check(Refused(exit) == "No known way, Den" && !suggested, "with nothing to enter it is the plain phrase");

	// The target's own room is known for the walk, but never where to look for it.
	NewGame({});
	explored = {RoomAt(1, 0), RoomAt(2, 0)};
	level.Fill(Left + 3 * RoomCells - 1, Top, Left + 3 * RoomCells - 1, Top + RoomCells - 1, Wall);
	Entity beside = Thing(Middle(3, 0));
	beside.name = "Den";
	ListEverywhere();
	Check(Refused(beside) == "No known way, Den. unexplored 2,1", "the room of the target is not the hint");

	// Seen shut all round on known ground: no exploring helps, and nothing is suggested.
	NewGame({});
	explored = levelRooms;
	std::erase_if(explored, [](const auto& room) { return room.id == RoomAt(0, 4).id; });
	level.Fill(Left + 4 * RoomCells, Top, Left + 4 * RoomCells, Top + RoomCells, Wall);
	level.Fill(Left + 4 * RoomCells, Top + RoomCells, Left + Width - 1, Top + RoomCells, Wall);
	ListEverywhere();
	Check(Refused(exit) == "No known way, Den" && !suggested, "a target walled off on known ground gives no hint");

	// Walls no one has seen are not told of: the hint is the same as with none.
	NewGame({});
	level.Fill(Left + 3 * RoomCells, Top, Left + 3 * RoomCells, Top + Height - 1, Wall);
	ListEverywhere();
	Check(Refused(exit) == "No known way, Den. unexplored 2,0", "a wall in unknown ground is not given away");

	// Walks not held to known ground say what they always did.
	NewGame({});
	ListEverywhere();
	level.Fill(Left + 4 * RoomCells - 1, Top, Left + 4 * RoomCells - 1, Top + Height - 1, Wall);
	Check(Refused(exit, true) == "No known way, Den", "a retreat gets no hint");
	KnownGroundService::SetWalksUnseen(true);
	Check(Refused(exit) == "No known way, Den", "nor does a walk over unexplored ground");
	World raw = Loaded(level, Start);
	Check(!KnownGroundService::Enterable(play, raw), "and H keeps its order");
}

// Walks as MovementService does: a look, the test for no way, then on as far as the loaded floor goes.
// Returns what was said when there was no way, empty when it got into the target's room.
std::string WalkInto(const Entity& target, int column, int row) {
	const auto bounds = NativeRooms::Subtiles(RoomAt(column, row));
	for (int look = 0; look < 40; ++look) {
		World world = Loaded(level, standing);
		KnownGroundService::Limit(play, world, Errand{&target, &target, false, look == 0});
		if (NativeRooms::Contains(bounds, static_cast<int>(standing.x), static_cast<int>(standing.y))) return {};
		Position ahead = standing;
		const auto* map = LevelMemory::Remember(play, world);
		const auto grid = Navigation::Build(world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
		if (LevelMemory::CutOff(play, world, target)
			|| !LevelRoute::Ahead(LevelMemory::PlanWay(*map, standing, target.position, 1, world.bodyPattern).path, grid, ahead)) {
			said.clear();
			suggested = 0;
			KnownGroundService::SayNoWay(play, world, target, std::nullopt);
			return said;
		}
		// A few cells a look, as a walk covers them.
		const double away = std::max({std::abs(ahead.x - standing.x), std::abs(ahead.y - standing.y), 1.0}), step = std::min(1.0, 8 / away);
		standing = {std::round(standing.x + (ahead.x - standing.x) * step), std::round(standing.y + (ahead.y - standing.y) * step)};
	}
	return "never ended";
}

void ARoomShutOnItsOwnSide() {
	NewGame({});
	ListEverywhere();
	// The room two to the right is shut by walls of its own towards the player, and open past it.
	level.Fill(Left + 2 * RoomCells, Top, Left + 2 * RoomCells, Top + RoomCells - 1, Wall);
	level.Fill(Left + 2 * RoomCells, Top + RoomCells - 1, Left + 3 * RoomCells - 1, Top + RoomCells - 1, Wall);
	const Entity room = Unexplored(2, 0).entity;
	const auto id = RoomAt(2, 0).id;
	const auto enterable = [&] { return *KnownGroundService::Enterable(play, Loaded(level, standing)); };
	Check(enterable().contains(id), "fixture: from afar the room is one to be entered");
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&room, &room, false, true});
	Check(!LevelMemory::CutOff(play, world, room), "and a walk there is not refused for walls no one has seen");
	const auto text = WalkInto(room, 2, 0);
	Check(standing.x > Left + RoomCells, "the walk goes to it");
	Check(text.starts_with("No known way, unexplored 2,0. unexplored "), "there its wall is on screen, and the walk says so and where else to look");
	Check(suggested && suggested != id && !enterable().contains(id), "neither the hint nor H's first places name it again");

	// A room that is open is walked into just the same.
	NewGame({});
	Check(WalkInto(Unexplored(2, 0).entity, 2, 0).empty(), "a room with no wall is entered");
}

void RefusedRooms() {
	NewGame({});
	ListEverywhere();
	Entity exit = Thing(Middle(4, 0));
	exit.name = "Den";
	const Entity room = Unexplored(2, 0).entity;
	const auto id = RoomAt(2, 0).id;
	const auto enterable = [&] { return *KnownGroundService::Enterable(play, Loaded(level, Start)); };
	Check(enterable().contains(id) && Refused(exit) == "No known way, Den. unexplored 2,0", "fixture: the room is the hint");
	(void)Refused(room);
	Check(!enterable().contains(id), "a room a walk was refused is no longer among those to go to first");
	Check(Refused(exit).starts_with("No known way, Den. unexplored") && suggested != id, "nor the hint");
	explored = {RoomAt(0, 2)};
	Check(enterable().contains(id) && Refused(exit) == "No known way, Den. unexplored 2,0", "until other ground is known");
}

// The rooms two and three to the right, past a wall with a gap three cells wide, are explored; what lies below is not.
void AShutDoor() {
	const int wall = Left + 2 * RoomCells, gap = Top + RoomCells / 2;
	const auto shut = [&](uint16_t with) {
		NewGame({{0, 0}, {1, 0}, {2, 0}, {3, 0}});
		ListEverywhere();
		level.Fill(wall, Top, wall, Top + Height - 1, Wall);
		level.Fill(wall, gap - 1, wall, gap + 1, with);
	};
	Entity exit = Thing(Middle(3, 0)), door = Thing({static_cast<double>(wall), static_cast<double>(gap)}, EntityModel::Kind::Object);
	exit.name = "Den";
	door.name = "Door";
	door.shutDoor = Generated::DoorSound::Wood;
	door.doorSpan = 3;
	Entity chest = door;
	chest.name = "Chest";
	chest.position.x -= 20;
	shut(CollisionWorld::Collision::Door);
	things = {chest, door};
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Check(world.view && !LevelMemory::CutOff(play, world, exit), "a shut door cuts nothing off");
	const auto text = WalkInto(exit, 3, 0);
	Check(text == "Blocked, Den. Door there" && !suggested, "the walk is blocked by the door, by name, and is sent to explore nowhere");
	// The rooms not known do not draw the walk to their edge either.
	const auto grid = Navigation::Build(world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
	const auto edge = [&](const RoomGraph::Graph& graph) {
		return RoomGraph::ChooseSubGoal(graph, grid, NativeRooms::Containing(graph.rooms, Start), NativeRooms::Containing(graph.rooms, exit.position)).known;
	};
	Check(edge(*LevelMemory::Rooms(play)) && !edge(*LevelMemory::Rooms(play, world)), "nor is it led to the edge of unknown rooms");
	const World raw = Loaded(level, Start);
	Check(LevelMemory::Rooms(play, raw)->rooms.size() == levelRooms.size(), "a walk not limited may be led by every room");

	// Chosen itself, the door is walked up to; opened, it lets the walk through.
	standing = Start;
	World toDoor = Loaded(level, Start);
	KnownGroundService::Limit(play, toDoor, Errand{&door, &door, false, true});
	Check(!LevelMemory::PlanWay(*LevelMemory::Remember(play, toDoor), Start, door.position, Play::Margin(door), toDoor.bodyPattern).path.empty(),
		"the door can be walked to");
	level.Fill(wall, gap - 1, wall, gap + 1, 0);
	Check(WalkInto(exit, 3, 0).empty(), "once it is open the walk goes through");

	shut(CollisionWorld::Collision::Object);
	Entity barrel = door;
	barrel.name = "Barrel";
	barrel.shutDoor = {};
	barrel.doorSpan = 0;
	barrel.footprint = {3, 3};
	things = {barrel};
	Check(WalkInto(exit, 3, 0) == "Blocked, Den. Barrel there", "a barrel in the only gap is named as well");
	things.clear();
	Check(Refused(exit) == "Blocked, Den", "what cannot be told goes without a name, as ground the game refused");
	things = {door};
	things[0].secretDoor = true;
	Check(Refused(exit) == "Blocked, Den", "and a secret door is not given away");
	// The room behind a door is not taken for one no walk gets into.
	const Entity room = Unexplored(3, 0).entity;
	explored.pop_back();
	things = {barrel};
	Check(Refused(room).starts_with("Blocked, ") && KnownGroundService::Enterable(play, Loaded(level, Start))->contains(room.placeId),
		"a room behind something named stays one to go to");
}

void Screens() {
	NewGame({});
	const Entity exit = Thing(Middle(4, 0));
	// Walked by the arrows, with no walk to look: the poll keeps what came on screen.
	standing = Middle(2, 0);
	BodyState::Sample();
	KnownGroundService::Tick();
	standing = Start;
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Check(!LevelMemory::CutOff(play, world, exit), "ground that was on screen is walked over, though not explored");
	Check(KnownGroundService::FriendRooms(play.level, levelRooms).empty(), "and is nobody else's");
	KnownGroundService::Forget(play.level);
	World forgotten = Loaded(level, Start);
	KnownGroundService::Limit(play, forgotten, Errand{&exit, &exit, false, true});
	Check(LevelMemory::CutOff(play, forgotten, exit), "forgetting the level forgets it too");
}

void Friends() {
	NewGame({});
	const Entity exit = Thing(Middle(4, 0));
	CorpseMemory::Owner raine;
	raine.id = Raine;
	raine.partyMember = raine.located = true;
	raine.level = Wilds;
	raine.position = Middle(2, 0);
	roster = {raine};
	standing = Start;
	Sleep(300); // the poll's own pace
	BodyState::Sample();
	KnownGroundService::Tick();
	const auto rooms = KnownGroundService::FriendRooms(play.level, levelRooms);
	Check(rooms.size() == 4, "the rooms round a friend are theirs");
	// Middle(2, 0) is two rooms off, past the screen's edge: seen through the friend alone.
	Check(KnownGroundService::SeenBefore(play, Start)(Middle(2, 0)) && !KnownGroundService::SeenBefore(play, Start)(Middle(2, 2)),
		"S counts a room on a friend's screen as seen, and no other");
	Check(KnownGroundService::FriendRooms(play.level + 1, levelRooms).empty(), "on their level alone");
	explored = {RoomAt(2, 0)};
	Check(KnownGroundService::FriendsOnly(play.level, levelRooms, Start).size() == 3, "and what the player explored too is not theirs only");
	World world = Loaded(level, Start);
	KnownGroundService::Limit(play, world, Errand{&exit, &exit, false, true});
	Check(world.view != 0 && !LevelMemory::CutOff(play, world, exit), "a walk crosses what a friend explored");
	++play.session;
	Check(KnownGroundService::FriendRooms(play.level, levelRooms).empty(), "another game has none of it");
}
}

namespace {
void SeenGround() {
	NewGame({});
	const Position arrived = Middle(2, 2), corner{arrived.x + 19, arrived.y - 19}; // in that room, off the screen
	visited = {RoomAt(2, 2), RoomAt(4, 4)};
	const auto seen = KnownGroundService::SeenBefore(play, arrived);
	Check(seen(arrived) && !seen(Middle(4, 2)), "what is on screen is seen, what is past it is not");
	Check(seen(Middle(4, 4)) && !seen(Middle(0, 4)), "so is a room stood in during an earlier game");
	Check(!seen(corner), "but not, whole, the room arrived in, which counts as stood in from the first step");
	standing = Middle(4, 2);
	visited = {RoomAt(2, 2), RoomAt(4, 4), RoomAt(0, 4)}; // what this game adds is not read again
	const auto later = KnownGroundService::SeenBefore(play, standing);
	Check(later(arrived) && !later(Middle(0, 2)) && !later(Middle(0, 4)), "behind the player is seen, ahead is not");
	KnownGroundService::Forget(Wilds);
	const auto forgot = KnownGroundService::SeenBefore(play, standing);
	Check(!forgot(arrived) && !forgot(Middle(4, 4)), "a level forgotten is seen no longer");
	visited.clear();
	roomsReadable = false;
	++play.session;
}
}

int main() {
	KnownGroundService::Register(nullptr);
	ExitPastUnknownGround();
	NothingMaskedIsLearnt();
	FreeWalks();
	ReadHalfway();
	TwoOpenings();
	TowardAPlayer();
	NoWayAndWhereToLook();
	ARoomShutOnItsOwnSide();
	RefusedRooms();
	AShutDoor();
	Screens();
	Friends();
	SeenGround();
	Passed();
	return 0;
}
