#pragma once

#include <cstdint>

// What the player can ask keyboard play for. No key is named here: key_bindings.h gives commands
// keys, the console and the pad post the same ones, and what a command does is the same either way.
namespace D2RAccess::Play {
enum class Command : uint32_t {
	None, Interact,
	// The jumps: the next thing of a kind as the target, or the one before.
	TargetNext, TargetPrevious, UnexploredNext, UnexploredPrevious, LootNext, LootPrevious, ObjectNext, ObjectPrevious,
	ExitNext, ExitPrevious, PlayerNext, PlayerPrevious, TownNext, TownPrevious,
	WalkToTarget, Retreat, Stop, RoomLayout, AreaDescription, Companions,
	ReadPrevious, ReadNext, ReadFirst, ReadLast, CompareItem, CompareEquipped, Repeat,
	// The settings list: open or shut it; open a group or change what the list stands on;
	// back to the groups; a setting one value down or up.
	Settings, SettingsChange, SettingsBack, SettingsLower, SettingsRaise,
	// The audible loot filter on or off (a tester, 2026-10-14).
	LootFilter,
	// Both of these in play and in a menu. The game has a key of its own that opens the right
	// hand's list of skills, and none for the left hand's.
	Swap, LeftSkill,
	// Holds: they last as long as they are held (Requests::Down and Up) and are never posted.
	Attack, Cast,
	// Console only, for the first live tests.
	TestRun, TestPlain, TestHalt, TestStatus, LogOn, LogOff,
	Explore, // chooses the unexplored ground to go to first, and walks there
};

inline constexpr Command Holds[] = {Command::Attack, Command::Cast};

constexpr bool IsHold(Command command) {
	for (const Command hold : Holds) if (hold == command) return true;
	return false;
}
}
