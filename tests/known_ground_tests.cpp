#include "known_ground.h"
#include "level_fixture.h"
#include "level_view.h"
#include "navigation_policy.h"
#include "test_support.h"

#include <string_view>

using namespace D2RAccess;
using namespace LevelFixture;
using KnownGround::Ids;
using KnownGround::Verdict;
using LevelRoute::Ground;
using LevelRoute::Reach;
using CollisionWorld::Position;

namespace {
constexpr uint16_t Wall = 0x0001;
uint64_t IdAt(const std::vector<NativeRooms::Room>& rooms, int column, int row) { return rooms[static_cast<size_t>(row) * Across + column].id; }
Position Middle(int column, int row) { return {Left + column * RoomCells + RoomCells / 2.0, Top + row * RoomCells + RoomCells / 2.0}; }

void Screens() {
	// The screen: |dx - dy| within 33 and |dx + dy| within 37.
	const Position at{1000, 1000};
	Check(KnownGround::OnScreen(at, {990, 990, 1010, 1010}), "the room stood in is on screen");
	Check(KnownGround::OnScreen(at, {900, 900, 1100, 1100}), "a room larger than the screen is, though none of its corners are");
	Check(KnownGround::OnScreen(at, {1018, 1018, 1058, 1058}), "a room whose corner is at the bottom of the screen touches it");
	Check(!KnownGround::OnScreen(at, {1019, 1019, 1059, 1059}), "one cell further it does not");
	Check(KnownGround::OnScreen(at, {1016, 960, 1056, 985}), "a room whose corner is at the right of the screen touches it");
	Check(!KnownGround::OnScreen(at, {1020, 960, 1060, 985}), "past the right edge it does not, though it lies in the box round the screen");
	// The screen's rightmost points lie along x - y = 33, from (33, 0) to (35, 2): a room there has no
	// corner on screen and holds none of the screen's corners' whole cells beyond that.
	Check(KnownGround::OnScreen(at, {1034, 990, 1074, 1030}), "a side that only the screen's own corner reaches touches it");
	Check(!KnownGround::OnScreen(at, {1036, 990, 1076, 1030}), "past that corner it does not");
	Check(!KnownGround::OnScreen(at, {1000, 1000, 1000, 1000}), "a room of no cells is nowhere");

	Level level;
	const auto rooms = level.Rooms();
	Ids touched;
	Check(KnownGround::Touch(Middle(2, 2), rooms, touched), "the rooms round the middle one come on screen");
	Check(touched == Ids{IdAt(rooms, 2, 2), IdAt(rooms, 1, 2), IdAt(rooms, 3, 2), IdAt(rooms, 2, 1), IdAt(rooms, 2, 3)},
		"the four beside it, and none past a corner");
	Check(!KnownGround::Touch(Middle(2, 2), rooms, touched), "the same look adds nothing");
	Check(KnownGround::Touch(Middle(0, 0), rooms, touched) && touched.contains(IdAt(rooms, 2, 2)) && touched.contains(IdAt(rooms, 0, 1)),
		"another look adds its rooms and keeps the first ones");
}

void Places() {
	Level level;
	const auto rooms = level.Rooms();
	Ids known;
	KnownGround::Add({Middle(3, 1), 1, 0}, rooms, known);
	Check(known == Ids{IdAt(rooms, 3, 1)}, "a thing's own room is known");
	known.clear();
	KnownGround::Add({Middle(3, 1), 1, IdAt(rooms, 4, 4)}, rooms, known);
	Check(known == Ids{IdAt(rooms, 4, 4)}, "an unexplored place is its own room, wherever its marker stands");
	known.clear();
	KnownGround::Add({Middle(3, 1), 1, 12345}, rooms, known);
	Check(known.empty(), "a room of no part of this level adds nothing");
	// The last cells of a border lie past the level's rooms.
	KnownGround::Add({{Left - 2.0, Top + 60.0}, 2, 0}, rooms, known);
	Check(known == Ids{IdAt(rooms, 0, 1)}, "a thing just off the level belongs to the nearest room");
	known.clear();
	KnownGround::Add({{Left - 4.0, Top + 60.0}, 2, 0}, rooms, known);
	Check(known.empty(), "and to none when it is further off than its margin");

	const LevelRoute::Pad here{Left + 5, Top + 5, 1}, there{Left + 165, Top + 5, 1}, next{Left + 175, Top + 5, 2}, far{Left + 5, Top + 165, 2};
	const std::vector<LevelRoute::Link> links{{here, there, false}, {next, far, true}};
	known = {IdAt(rooms, 1, 1)};
	KnownGround::AddLandings(links, rooms, known);
	Check(known.size() == 1, "a pad in an unknown room leads nowhere known");
	known = {IdAt(rooms, 0, 0)};
	KnownGround::AddLandings(links, rooms, known);
	Check(known == Ids{IdAt(rooms, 0, 0), IdAt(rooms, 4, 0)}, "a pad in a known room makes its landing known, and not where the next pad leads");
}

void Verdicts() {
	Level level;
	const auto rooms = level.Rooms();
	const Position player = Middle(0, 0);
	const KnownGround::Facts limited{false, false, false, true};
	const auto judge = [&](auto change) { auto facts = limited; change(facts); return KnownGround::Judge(facts, rooms, player); };
	Check(KnownGround::Judge(limited, rooms, player) == Verdict::Limited, "a walk is held to known ground");
	Check(judge([](auto& f) { f.walksUnseen = true; }) == Verdict::WalksUnseen, "the setting frees it");
	Check(judge([](auto& f) { f.retreat = true; }) == Verdict::Retreat, "a retreat is free");
	Check(judge([](auto& f) { f.shown = true; }) == Verdict::Shown, "a town is known whole");
	Check(judge([](auto& f) { f.record = false; }) == Verdict::NoRecord, "with no word of what is explored the walk is free");
	Check(KnownGround::Judge(limited, {}, player) == Verdict::NoRooms, "with no rooms read the walk is free");
	Check(KnownGround::Judge(limited, rooms, {Left - 50.0, Top - 50.0}) == Verdict::OffRooms, "a player in no room walks free");
	for (const auto verdict : {Verdict::NoRooms, Verdict::OffRooms, Verdict::NoRecord, Verdict::NoMap})
		Check(KnownGround::Failed(verdict), "what could not be read is told apart, for the log");
	for (const auto verdict : {Verdict::Limited, Verdict::WalksUnseen, Verdict::Retreat, Verdict::Shown, Verdict::AllKnown})
		Check(!KnownGround::Failed(verdict), "what is as it should be is no failure");
	for (int i = 0; i <= static_cast<int>(Verdict::AllKnown); ++i)
		Check(!std::string_view(KnownGround::Name(static_cast<Verdict>(i))).empty(), "every verdict has words for the log");
	Check(KnownGround::Unknown(rooms, {IdAt(rooms, 0, 0)}).size() == rooms.size() - 1, "every other room is unknown");
}

void Hints() {
	// The player in the top left room, known with the one right of it; a wall closes the way down from both.
	Level level;
	const auto rooms = level.Rooms();
	level.Fill(Left, Top + RoomCells - 1, Left + 2 * RoomCells - 1, Top + RoomCells - 1, Wall);
	const Position player = Middle(0, 0);
	LevelRoute::Memory memory;
	Check(memory.Begin(1, 1, rooms), "fixture: the map begins");
	(void)memory.Learn(level.Loaded(player, Down));
	const Ids known{IdAt(rooms, 0, 0), IdAt(rooms, 1, 0)};
	const auto unknown = KnownGround::Unknown(rooms, known);
	const Reach reach(memory.Veiled(unknown, Ground::Hidden, 9), player, 1);
	Check(KnownGround::Enterable(reach, rooms[2], false), "the unexplored room past open ground can be entered");
	Check(!KnownGround::Enterable(reach, rooms[Across + 2], false), "the one at its corner alone cannot");
	Check(!KnownGround::Enterable(reach, rooms[3], false), "nor the one past another unexplored one");
	Check(KnownGround::Enterable(reach, rooms[1], true), "a known room is entered by walking into it");
	std::vector<NativeRooms::Room> enterable;
	for (const auto& room : unknown)
		if (KnownGround::Enterable(reach, room, false)) enterable.push_back(room);
	Check(!enterable.empty() && KnownGround::Nearest(Middle(4, 0), enterable) == IdAt(rooms, 2, 0), "the hint is the room to enter nearest the target");
	Check(!KnownGround::Nearest(Middle(4, 0), {}), "with nothing to enter there is no hint");
	// Behind walls the player has seen all round, no exploring gets there, and there is no hint either.
	const auto free = LevelRoute::Area::Of(NativeRooms::Subtiles(rooms[4]));
	Check(KnownGround::MayLeadOn(Reach(memory.Veiled(unknown, Ground::Unseen, 10), player, 1), free), "past unknown ground there may be a way");
	Level shut;
	shut.Fill(Left, Top + RoomCells - 1, Left + 2 * RoomCells - 1, Top + RoomCells - 1, Wall);
	shut.Fill(Left + 2 * RoomCells - 1, Top, Left + 2 * RoomCells - 1, Top + RoomCells - 1, Wall);
	LevelRoute::Memory walled;
	Check(walled.Begin(1, 1, rooms), "fixture: the walled map begins");
	(void)walled.Learn(shut.Loaded(player, Down));
	Check(!KnownGround::MayLeadOn(Reach(walled.Veiled(unknown, Ground::Unseen, 11), player, 1), free), "past walls seen all round there is none");
	// A wall that only hidden ground holds is not told: the answer is as if it were not there.
	Level secret;
	secret.Fill(Left + 3 * RoomCells, Top, Left + 3 * RoomCells, Top + Height - 1, Wall);
	LevelRoute::Memory far;
	Check(far.Begin(1, 1, rooms), "fixture: the map with a hidden wall begins");
	(void)far.Learn(secret.Loaded(player, Down));
	Check(Reach(far, player, 1).Within(free) == Reach::Answer::CutOff && KnownGround::MayLeadOn(Reach(far.Veiled(unknown, Ground::Unseen, 12), player, 1), free),
		"a wall in unknown ground is not given away");
	const std::vector<NativeRooms::Room> two{rooms[4 * Across], rooms[2]};
	Check(KnownGround::Nearest(Middle(4, 1), two) == IdAt(rooms, 2, 0) && KnownGround::Nearest(Middle(0, 3), two) == IdAt(rooms, 0, 4),
		"of two it is the one whose edge is nearer the target, not the player");
}
}

int main() {
	Screens();
	Places();
	Verdicts();
	Hints();
	Passed();
	return 0;
}
