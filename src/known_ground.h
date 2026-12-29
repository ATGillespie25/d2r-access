#pragma once

#include "combat_target.h"
#include "level_route.h"
#include "native_rooms.h"
#include "pad_links.h"
#include "collision_world.h"

#include <cstdint>
#include <optional>
#include <set>
#include <vector>

// Which ground a walk may cross: whole rooms of the level, those the player or their party has explored
// and those that have been on the player's own screen. That the game has loaded a room makes it no
// known ground: a sighted player sees no further than the screen. docs/exploration.md#known-ground
// Pure logic, unit-tested without the game.
namespace D2RAccess::KnownGround {
using NativeRooms::Room;
using CollisionWorld::Position;

using Ids = std::set<uint64_t>; // rooms, by NativeRooms::Room::id

// Whether any part of a room is on the screen of a player at `centre` (CombatTarget::Screen).
bool OnScreen(Position centre, const NativeRooms::Bounds& room, const CombatTarget::Screen& screen = {});
// The rooms on that screen join `touched`; true when one was new.
bool Touch(Position centre, const std::vector<Room>& rooms, Ids& touched, const CombatTarget::Screen& screen = {});

// Where a walk goes. The room holding it counts as known: the player was told of the thing. Of a room walked
// to for itself they were told no more than where it is, so its ground stays unknown to that walk.
struct Place {
	Position at;
	int margin = 0;    // a thing in no room, as the last cells of a border: the nearest room this near
	uint64_t room = 0; // the thing is this room itself
};
void Add(const Place& place, const std::vector<Room>& rooms, Ids& known);
// A teleport pad in a known room leads to known ground, or what lies past it could never be explored.
// One hop: a pad of the room landed in adds nothing until that room is known by itself.
void AddLandings(const std::vector<LevelRoute::Link>& links, const std::vector<Room>& rooms, Ids& known);

// Whether a walk is held to known ground, and if not, why. It is there for fairness and must never
// strand the player, so whatever cannot be read leaves the walk free.
// NoMap and AllKnown are the caller's: the level's map is not kept, and no room of it is unknown.
enum class Verdict : uint8_t { Limited, WalksUnseen, Retreat, Shown, NoRooms, OffRooms, NoRecord, NoMap, AllKnown };
struct Facts {
	bool walksUnseen = false; // the setting
	bool retreat = false;
	bool shown = false;       // a town, and a strip only passed through on the way to its gate (PassThrough)
	bool record = false;      // what is explored could be read
};
Verdict Judge(const Facts& facts, const std::vector<Room>& rooms, Position player);
// For the log.
const char* Name(Verdict verdict);
// True for what should have been readable and was not.
bool Failed(Verdict verdict);
std::vector<Room> Unknown(const std::vector<Room>& rooms, const Ids& known);

// The body cannot stand right beside hidden ground, so one step off a room is at its edge.
inline constexpr int EdgeWithin = 2;
// Whether an unexplored room can be gone to now, on a map without the unknown rooms: walked into when it
// is known, else got to the edge of. Not at a corner alone, which leads into no room.
bool Enterable(const LevelRoute::Reach& reach, const Room& room, bool known);

// Whether a way to `goal`, max exclusive, may lie through unknown ground: on a map where that counts as
// not seen yet, the goal is not cut off. The caller leaves the goal's own room out of the known ones, and
// never asks this of the level's whole map: the answer would tell what hidden ground looks like.
bool MayLeadOn(const LevelRoute::Reach& reach, const NativeRooms::Bounds& goal);
// The room of `enterable` nearest `target`, to its nearest edge; the first of two as near.
std::optional<uint64_t> Nearest(Position target, const std::vector<Room>& enterable);
// How far a place is from a room, zero inside it.
double Away(Position place, const NativeRooms::Bounds& room);
}
