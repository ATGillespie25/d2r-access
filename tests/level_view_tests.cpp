#include "known_ground.h"
#include "level_fixture.h"
#include "level_route.h"
#include "level_view.h"
#include "navigation_grid.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <vector>

// A walk held to known ground: the masked world, the copy of the map that goes with it, and the ways over them.
using namespace D2RAccess;
using namespace LevelFixture;
using LevelRoute::Ground;
using LevelRoute::Memory;
using LevelRoute::Reach;
using LevelRoute::View;
using CollisionWorld::Position;
using CollisionWorld::World;

namespace {
constexpr uint16_t Wall = 0x0001;
constexpr int Body = 1;
Position Middle(int column, int row) { return {Left + column * RoomCells + RoomCells / 2.0, Top + row * RoomCells + RoomCells / 2.0}; }
size_t Index(int column, int row) { return static_cast<size_t>(row) * Across + column; }

struct Fixture {
	Level level;
	std::vector<NativeRooms::Room> rooms = level.Rooms();
	Memory raw;
	World Look(Position player, int reach = Down) {
		if (!raw.Revision()) Check(raw.Begin(1, 1, rooms), "fixture: the map begins");
		World world = level.Loaded(player, reach, Body);
		(void)raw.Learn(world);
		return world;
	}
	// Every room but these.
	std::vector<NativeRooms::Room> AllBut(std::initializer_list<size_t> known) const {
		KnownGround::Ids ids;
		for (const size_t index : known) ids.insert(rooms[index].id);
		return KnownGround::Unknown(rooms, ids);
	}
};
LevelRoute::Way WayTo(const Memory& memory, Position from, Position to) { return LevelRoute::Plan().From(memory, from, to, 1, Body); }
Reach::Answer Answered(const Memory& memory, Position from, Position to) { return Reach(memory, from, Body).To(to, 1); }

void NothingMaskedIsLearnt() {
	Fixture f;
	const Position player = Middle(0, 0);
	World world = f.Look(player);
	const auto cells = f.raw.Cells();
	const auto revision = f.raw.Revision();
	View view;
	view.Limit(f.raw, world, {f.AllBut({0})}, 1000);
	Check(world.view != 0, "a masked world is stamped");
	const Position hidden = Middle(1, 0);
	const auto x = static_cast<int>(hidden.x), y = static_cast<int>(hidden.y);
	Check(world.Cell(x, y) != CollisionWorld::State::Open && world.Cell(static_cast<int>(player.x), static_cast<int>(player.y)) == CollisionWorld::State::Open,
		"fixture: the room not known is shut in it, and the known one open");
	Check(!f.raw.Learn(world) && f.raw.Revision() == revision && f.raw.Cells() == cells, "the level's map learns nothing from it");
	// Not even what it shows rightly, and not for the map of the level beside.
	f.level.Fill(Left + 5, Top + 5, Left + 5, Top + 8, Wall);
	World changed = f.level.Loaded(player, Down, Body);
	view.Limit(f.raw, changed, {f.AllBut({0})}, 1001);
	Check(!f.raw.Learn(changed) && f.raw.Cells() == cells, "nor from the known part of a masked one");
	Memory beside;
	Check(beside.Begin(1, 2, f.rooms), "fixture: the map of a level beside begins");
	Check(!beside.LearnBeside(changed) && beside.Revision() == 1, "nor does the map of the level beside it");
	changed.view = 0;
	Check(f.raw.Learn(changed), "fixture: the stamp is what kept it out");
}

void Revisions() {
	Fixture f;
	const Position player = Middle(0, 0);
	World world = f.Look(player, 0);
	View view;
	const auto hidden = f.AllBut({0});
	Check(view.Of(world) == nullptr, "a world not stamped has no view");
	view.Limit(f.raw, world, {hidden}, 1000);
	const auto* copy = view.Of(world);
	Check(copy && copy->Revision() == world.view && copy->Revision() > (uint64_t{1} << 63) && f.raw.Revision() < (uint64_t{1} << 63),
		"a view's revision is none a map of its own ever has");
	const auto first = world.view;

	// The raw map alone changed: the view waits its second.
	World later = f.Look(player, 1);
	view.Limit(f.raw, later, {hidden}, 1000 + LevelRoute::ViewRefreshMs - 1);
	Check(later.view == first, "a view is not taken again while its time runs");
	Check(view.Of(world) != nullptr, "and serves the look before as well");
	view.Limit(f.raw, later, {hidden}, 1000 + LevelRoute::ViewRefreshMs);
	const auto second = later.view;
	Check(second != first && view.Of(world) == nullptr, "after it, the view is taken again, and the look before has none");
	World same = f.Look(player, 1);
	view.Limit(f.raw, same, {hidden}, 90'000);
	Check(same.view == second, "with nothing learnt it stands however long");

	// At once for a walk that begins, for what was refused, for other rooms and for what they count as.
	uint64_t now = 90'001, last = second;
	const auto taken = [&](const View::Limits& limits, bool learn, std::string_view what) {
		if (learn) {
			f.level.At(Left + 3 + static_cast<int>(now % 30), Top + 3) = Wall;
		}
		World look = f.Look(player, 1);
		view.Limit(f.raw, look, limits, ++now);
		Check(look.view != last, what);
		last = look.view;
	};
	taken({hidden, Ground::Hidden, true}, true, "a walk that begins plans on everything learnt");
	view.Expire();
	taken({hidden}, true, "a refused cell is in the view at once");
	taken({f.AllBut({0, 1})}, false, "a room that became known is in the view at once");
	taken({f.AllBut({0, 1}), Ground::Unseen}, false, "so is another count for the unknown ones");
	World gone = f.Look(player, 1);
	view.Limit(f.raw, gone, {hidden}, ++now);
	view.Clear();
	Check(view.Of(gone) == nullptr, "a cleared view serves nothing");
	World after = f.Look(player, 1);
	view.Limit(f.raw, after, {hidden}, ++now);
	Check(after.view > gone.view && view.Of(gone) == nullptr, "and the next one is not taken for it");
}

void Ways() {
	// The way straight along the top row crosses room 1; the way round goes by the second row.
	Fixture f;
	const Position player = Middle(0, 0), exit = Middle(2, 0);
	{
		World world = f.Look(player);
		const auto free = WayTo(f.raw, player, exit);
		Check(!free.path.empty(), "fixture: free, the way is straight");
		View view;
		view.Limit(f.raw, world, {f.AllBut({Index(0, 0), Index(0, 1), Index(1, 1), Index(2, 1), Index(2, 0)})}, 1000);
		const auto round = WayTo(*view.Of(world), player, exit);
		Check(!round.path.empty() && !round.guess && round.path.size() > free.path.size(), "a way round over known ground is found when the short one is unknown");
		const auto unknown = NativeRooms::Subtiles(f.rooms[1]);
		for (const auto& cell : round.path)
			Check(!NativeRooms::Contains(unknown, static_cast<int>(cell.x), static_cast<int>(cell.y)), "and never enters the unknown room");
	}
	{
		// An exit past unknown ground is refused; once the room between is known it is walked to.
		View view;
		World world = f.Look(player);
		view.Limit(f.raw, world, {f.AllBut({Index(0, 0), Index(2, 0)})}, 1000);
		const auto* limited = view.Of(world);
		Check(WayTo(*limited, player, exit).path.empty(), "past unknown ground alone there is no way to an exit");
		Check(Answered(*limited, player, exit) == Reach::Answer::CutOff && Answered(f.raw, player, exit) == Reach::Answer::Reached,
			"it is cut off for this walk, and not for the scanner's map");
		World known = f.Look(player);
		view.Limit(f.raw, known, {f.AllBut({Index(0, 0), Index(1, 0), Index(2, 0)})}, 1001);
		const auto way = WayTo(*view.Of(known), player, exit);
		Check(!way.path.empty() && !way.guess && way.path.size() == WayTo(f.raw, player, exit).path.size(), "once the room between is known it is the straight way");
		Check(Answered(*view.Of(known), player, exit) == Reach::Answer::Reached, "and the exit is no longer cut off");
	}
	{
		// A room known from an earlier game and not loaded in this one: no collision yet, a guess as ever.
		Fixture fresh;
		World world = fresh.Look(player, 0);
		View view;
		view.Limit(fresh.raw, world, {fresh.AllBut({Index(0, 0), Index(1, 0), Index(2, 0)})}, 1000);
		const auto way = WayTo(*view.Of(world), player, exit);
		Check(!way.path.empty() && way.guess, "known ground the game has not loaded is crossed as a guess");
	}
	{
		// A room walked to for itself is out of the world like the rest, and may be headed into.
		World world = f.Look(player);
		View view;
		auto hidden = f.AllBut({Index(0, 0), Index(1, 0), Index(2, 0)});
		view.Limit(f.raw, world, {hidden, Ground::Hidden, false, {f.rooms[2]}}, 1000);
		const auto x = static_cast<int>(exit.x), y = static_cast<int>(exit.y);
		Check(world.Cell(x, y) == CollisionWorld::State::Unknown && view.Of(world)->At(x, y) == Ground::Unseen, "a room asked for is masked, and not hidden");
		Check(WayTo(*view.Of(world), player, exit).guess && view.Hides(f.rooms[3].id) && !view.Hides(f.rooms[2].id), "a way may head into it, and into no other");
		const auto before = world.view;
		World later = f.Look(player);
		view.Limit(f.raw, later, {hidden, Ground::Hidden, false, {}}, 1001);
		Check(later.view != before, "and it is another view once that room is known");
	}
	{
		// Nothing unknown: the same world and the same way as without a view.
		World world = f.Look(player), masked = world;
		View view;
		view.Limit(f.raw, masked, {}, 1000);
		for (size_t i = 0; i < world.rooms.size(); ++i) Check(masked.rooms[i].cells == world.rooms[i].cells, "with every room known nothing is masked");
		const auto way = WayTo(*view.Of(masked), player, exit), free = WayTo(f.raw, player, exit);
		Check(way.path.size() == free.path.size(), "and the way is the same");
	}
}

void TowardAFriend() {
	// Another player two rooms off, the room between unknown and closed by a wall but for its last rows.
	Fixture f;
	const Position player = Middle(0, 0), other = Middle(2, 0);
	f.level.Fill(Left + 60, Top, Left + 60, Top + 34, Wall);
	World world = f.Look(player);
	View view;
	view.Limit(f.raw, world, {f.AllBut({Index(0, 0)}), Ground::Unseen}, 1000);
	const auto way = WayTo(*view.Of(world), player, other);
	Check(!way.path.empty() && way.guess, "the walk heads for them through ground not known");
	const auto shut = [&](const Position& cell) { return f.level.At(static_cast<int>(cell.x), static_cast<int>(cell.y)) == Wall; };
	Check(std::any_of(way.path.begin(), way.path.end(), shut), "and the wall there, loaded but not seen yet, does not steer it");
	const auto grid = Navigation::Build(world, Navigation::MaxRadius, CollisionWorld::Layer::Terrain, false);
	Position ahead;
	Check(LevelRoute::Ahead(way.path, grid, ahead) && ahead.x < Left + RoomCells && ahead.x > Left + RoomCells - 4,
		"it is ordered as far as the ground known goes");
	// The room came on screen: its wall counts from then on.
	const Position nearer{Left + RoomCells - 5.0, player.y};
	World seen = f.Look(nearer);
	view.Limit(f.raw, seen, {f.AllBut({Index(0, 0), Index(1, 0)}), Ground::Unseen}, 1001);
	const auto round = WayTo(*view.Of(seen), nearer, other);
	Check(!round.path.empty(), "it goes on");
	Check(std::none_of(round.path.begin(), round.path.end(), shut), "round the wall it has now met");
}

void Neighbours() {
	// The level beside begins where this one ends, and its first cells are loaded and lie in the map's bounds:
	// this level is taken here as all rooms but the last column.
	Fixture f;
	std::vector<NativeRooms::Room> own;
	for (int row = 0; row < Down; ++row)
		for (int column = 0; column + 1 < Across; ++column) own.push_back(f.rooms[Index(column, row)]);
	own.push_back(f.rooms[Index(4, 4)]); // one room of its own keeps the last column in its bounds
	Memory raw;
	Check(raw.Begin(1, 1, own), "fixture: the map begins");
	const Position player = Middle(3, 0);
	World world = f.level.Loaded(player, 1, Body);
	const World before = world;
	(void)raw.Learn(world);
	View view;
	view.Limit(raw, world, {KnownGround::Unknown(own, {f.rooms[3].id})}, 1000);
	const Position across = Middle(4, 0);
	const auto x = static_cast<int>(across.x), y = static_cast<int>(across.y);
	Check(raw.At(x, y) == Ground::Open && view.Of(world)->At(x, y) == Ground::Open, "what the map holds of the level beside stays in the view");
	Check(world.Cell(x, y) == CollisionWorld::State::Open && before.Cell(x, y) == CollisionWorld::State::Open, "and in the world, where the crossings are looked for");
	const Position unknown = Middle(2, 0);
	Check(view.Of(world)->At(static_cast<int>(unknown.x), static_cast<int>(unknown.y)) == Ground::Hidden, "while this level's unknown rooms are hidden");
}
}

int main() {
	NothingMaskedIsLearnt();
	Revisions();
	Ways();
	TowardAFriend();
	Neighbours();
	Passed();
	return 0;
}
