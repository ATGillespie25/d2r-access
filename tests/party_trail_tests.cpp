#include "level_fixture.h"
#include "party_trail.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace LevelFixture;
using KnownGround::Ids;
using PartyTrail::Ledger;
using PartyTrail::Sample;
using Radar::Position;

namespace {
constexpr uint32_t Me = 1, Raine = 2, Bran = 3;
constexpr uint64_t Session = 7;
constexpr int Here = 1, There = 2;
Position Middle(int column, int row) { return {Left + column * RoomCells + RoomCells / 2.0, Top + row * RoomCells + RoomCells / 2.0}; }
uint64_t IdAt(const std::vector<NativeRooms::Room>& rooms, int column, int row) { return rooms[static_cast<size_t>(row) * Across + column].id; }
Sample Roster(uint32_t member, int level, Position at) { return {member, level, at, false, true}; }
Sample Live(uint32_t member, int level, Position at) { return {member, level, at, true, true}; }
const std::vector<NativeRooms::Room> Rooms = Level{}.Rooms();

void Screens() {
	Ledger ledger;
	ledger.Observe(Session, Me, {Roster(Raine, Here, Middle(2, 2))}, 1000);
	Check(ledger.Points(Here) == 1, "where a friend stood is kept once");
	Check(ledger.Touched(Here, Rooms) == Ids{IdAt(Rooms, 2, 2), IdAt(Rooms, 1, 2), IdAt(Rooms, 3, 2), IdAt(Rooms, 2, 1), IdAt(Rooms, 2, 3)},
		"it makes known what was on their screen, and no more");
	ledger.Observe(Session, Me, {Roster(Raine, Here, Middle(2, 2))}, 1250);
	Check(ledger.Points(Here) == 1, "standing still adds nothing");
	Check(ledger.Touched(There, Rooms).empty(), "another level has none of it");
	// Two places 40 apart: the screens round them meet, whatever joined them.
	ledger.Observe(Session, Me, {Roster(Raine, Here, Middle(3, 2))}, 1251);
	Check(ledger.Points(Here) == 2, "too fast to have run, so no line is drawn");
	Check(ledger.Touched(Here, Rooms).contains(IdAt(Rooms, 4, 2)) && ledger.Touched(Here, Rooms).contains(IdAt(Rooms, 1, 2)),
		"what was found first is kept, and the new place adds its screen");
}

void Gaps() {
	const Position from = Middle(0, 0), to{from.x + 72, from.y}, far{from.x + 160, from.y};
	const auto after = [&](Position next, uint64_t ms, bool live = false) {
		Ledger ledger;
		ledger.Observe(Session, Me, {{Raine, Here, from, live, true}}, 1000);
		ledger.Observe(Session, Me, {{Raine, Here, next, live, true}}, 1000 + ms);
		return ledger.Points(Here);
	};
	Check(after(to, 6000) > 5, "a short gap run in the time it took is filled");
	Check(after(to, 1000) == 2, "one too fast for running is not: a teleport");
	Check(after(far, 60'000) == 2, "nor one too long to know the way of, however slow");
	{
		// The roster names one place until the next arrives: the run began when the first was seen.
		Ledger ledger;
		for (uint64_t now = 1000; now < 6000; now += 250) ledger.Observe(Session, Me, {Roster(Raine, Here, from)}, now);
		ledger.Observe(Session, Me, {Roster(Raine, Here, to)}, 6000);
		Check(ledger.Points(Here) > 5, "a place the roster was slow to change is joined to the next");
	}
	{
		// A unit in view is read as it is: standing for five seconds and gone the next poll is a teleport.
		Ledger ledger;
		for (uint64_t now = 1000; now < 6000; now += 250) ledger.Observe(Session, Me, {Live(Raine, Here, from)}, now);
		ledger.Observe(Session, Me, {Live(Raine, Here, to)}, 6000);
		Check(ledger.Points(Here) == 2, "a teleport in view leaves its gap");
	}
	{
		Ledger ledger;
		ledger.Observe(Session, Me, {Roster(Raine, Here, from), Roster(Bran, Here, to)}, 1000);
		ledger.Observe(Session, Me, {Roster(Raine, Here, from), Roster(Bran, Here, to)}, 60'000);
		Check(ledger.Points(Here) == 2, "two friends are not joined to each other");
	}
}

void Levels() {
	// The number of the level arrives first, with the old level's place.
	Ledger ledger;
	const Position old = Middle(1, 1), arrived = Middle(3, 3);
	ledger.Observe(Session, Me, {Roster(Raine, There, old)}, 1000);
	ledger.Observe(Session, Me, {Roster(Raine, Here, old)}, 1250);
	ledger.Observe(Session, Me, {Roster(Raine, Here, old)}, 9000);
	Check(ledger.Points(Here) == 0, "a place left over from the last level is not counted on this one");
	ledger.Observe(Session, Me, {Roster(Raine, Here, arrived)}, 9250);
	Check(ledger.Points(Here) == 1 && ledger.Points(There) == 1, "the first new one is, and no line joins the two levels");
	const auto moves = ledger.TakeMoved();
	Check(moves.size() == 1 && moves[0].member == Raine && moves[0].level == Here && moves[0].afterMs == 8250 && ledger.TakeMoved().empty(),
		"each change of a place is told once, with how long it took");

	// Ground of a level not entered yet waits for its rooms.
	Check(!ledger.Touched(There, Rooms).empty(), "a level's points become rooms whenever its rooms are known");
	// The place arrived first: it is no part of the level still named.
	ledger.Observe(Session, Me, {Roster(Raine, Here, {9000, 9000})}, 9500);
	const auto touched = ledger.Touched(Here, Rooms);
	Check(ledger.Points(Here) == 2 && touched == Ids{IdAt(Rooms, 3, 3), IdAt(Rooms, 2, 3), IdAt(Rooms, 4, 3), IdAt(Rooms, 3, 2), IdAt(Rooms, 3, 4)},
		"a place off every room adds nothing");

	// Rooms built later, and rooms of another map under the same number.
	const std::vector<NativeRooms::Room> first(Rooms.begin(), Rooms.begin() + 3 * Across);
	Ledger grown;
	grown.Observe(Session, Me, {Roster(Raine, Here, Middle(2, 3))}, 1000);
	Check(grown.Touched(Here, first).empty(), "fixture: the room stood in is not listed yet");
	Check(grown.Touched(Here, Rooms).contains(IdAt(Rooms, 2, 3)), "a room added to the level later is known all the same");
}

void Sources() {
	Ledger ledger;
	ledger.Observe(Session, Me, {Roster(Raine, Here, Middle(0, 0)), Live(Raine, Here, Middle(3, 3))}, 1000);
	Check(ledger.Points(Here) == 1 && ledger.Touched(Here, Rooms).contains(IdAt(Rooms, 3, 3)) && !ledger.Touched(Here, Rooms).contains(IdAt(Rooms, 0, 0)),
		"a friend in view is where they are, whatever the roster still says");
	Ledger others;
	others.Observe(Session, Me, {{Bran, Here, Middle(1, 1), false, false}, {Bran, Here, Middle(1, 1), true, false},
		Roster(Me, Here, Middle(2, 2)), Live(Me, Here, Middle(2, 2))}, 1000);
	Check(others.Points(Here) == 0, "one of another party explores nothing for the player, nor does the player's own entry");
	Ledger unsent;
	unsent.Observe(Session, Me, {Roster(Raine, Here, {})}, 1000);
	Check(unsent.Points(Here) == 0, "no place sent yet is no place");
}

void Lifetime() {
	Ledger ledger;
	ledger.Observe(Session, Me, {Roster(Raine, Here, Middle(0, 0)), Roster(Bran, There, Middle(0, 0))}, 1000);
	ledger.Forget(Here);
	Check(ledger.Points(Here) == 0 && ledger.Touched(Here, Rooms).empty() && ledger.Points(There) == 1, "a level forgotten is empty, and the others are kept");
	ledger.Observe(Session, Me, {Roster(Raine, Here, {Left + 90.0, Top + 20.0})}, 60'000);
	Check(ledger.Points(Here) == 1, "and no line runs back over it");
	ledger.Observe(Session + 1, Me, {}, 61'000);
	Check(ledger.Points(Here) == 0 && ledger.Points(There) == 0, "another game starts from nothing");

	Ledger full;
	uint64_t now = 1000;
	for (int i = 0; i < static_cast<int>(PartyTrail::MaxPoints) + 5; ++i)
		full.Observe(Session, Me, {Live(Raine, Here, {1000.0 + (i % 100) * 100, 1000.0 + (i / 100) * 100})}, ++now);
	Check(full.Points(Here) == PartyTrail::MaxPoints, "a level holds so many points and no more");
	Check(full.TakeFull() == Here && full.TakeFull() == 0, "that is told once");
	full.Observe(Session, Me, {Live(Raine, Here, {5, 5000})}, ++now);
	Check(full.TakeFull() == 0, "and not again for the same level");
}
}

int main() {
	Screens();
	Gaps();
	Levels();
	Sources();
	Lifetime();
	Passed();
	return 0;
}
