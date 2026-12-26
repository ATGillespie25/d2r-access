#pragma once

#include <cstdint>

// What the player can ask keyboard play for. No key is named here: key_bindings.h gives commands
// keys, the console and the pad post the same ones, and what a command does is the same either way.
namespace D2RAccess::Play {
enum class Command : uint32_t {
	None,
	Act, ActInPlace, // on the target: use it, walk to it, strike it once; in place, a strike doesn't walk
	// The jumps: the next thing of a kind as the target, or the one before.
	TargetNext, TargetPrevious, UnexploredNext, UnexploredPrevious, LootNext, LootPrevious, ObjectNext, ObjectPrevious,
	ExitNext, ExitPrevious, PlayerNext, PlayerPrevious, TownNext, TownPrevious,
	// The nearest of a kind, whatever was heard before.
	EnemyNearest, UnexploredNearest, LootNearest, ObjectNearest, ExitNearest, PlayerNearest, TownNearest,
	WalkToTarget, Retreat, Stop, RoomLayout, AreaDescription, Companions,
	ReadPrevious, ReadNext, ReadFirst, ReadLast, CompareItem, CompareEquipped, Repeat,
	// The settings list: open or shut it; open a group or change what the list stands on;
	// back to the groups; a setting one value down or up.
	Settings, SettingsChange, SettingsBack, SettingsLower, SettingsRaise,
	// The audible loot filter on or off (a tester, 2026-10-14).
	LootFilter,
	Swap, // in play and in a menu
	// The game's own screens, each opened and shut the same way.
	QuestLog, CharacterScreen, RightSkills, LeftSkills,
	RunOrWalk, // how the mod's walks go
	// Holds: they last as long as they are held (Requests::Down and Up) and are never posted.
	Attack, Cast,
	Toward, Away, // walk to the target; back away from the enemies
	// Console only, for the first live tests.
	TestRun, TestPlain, TestHalt, TestStatus, LogOn, LogOff,
	Explore, // chooses the unexplored ground to go to first, and walks there
};

inline constexpr Command Holds[] = {Command::Attack, Command::Cast, Command::Toward, Command::Away};

// Done once however long the key is down: a repeat would shut the screen it opened, act twice, or say
// the same thing over and over. A held jump key would survey the level and cut its own answer off at each repeat.
inline constexpr Command Onces[] = {Command::Act, Command::ActInPlace, Command::QuestLog, Command::CharacterScreen,
	Command::RightSkills, Command::LeftSkills, Command::RunOrWalk,
	Command::TargetNext, Command::TargetPrevious, Command::UnexploredNext, Command::UnexploredPrevious, Command::LootNext, Command::LootPrevious,
	Command::ObjectNext, Command::ObjectPrevious, Command::ExitNext, Command::ExitPrevious, Command::PlayerNext, Command::PlayerPrevious,
	Command::TownNext, Command::TownPrevious,
	Command::EnemyNearest, Command::UnexploredNearest, Command::LootNearest, Command::ObjectNearest, Command::ExitNearest,
	Command::PlayerNearest, Command::TownNearest};

constexpr bool IsHold(Command command) {
	for (const Command hold : Holds) if (hold == command) return true;
	return false;
}
constexpr bool IsOnce(Command command) {
	for (const Command once : Onces) if (once == command) return true;
	return false;
}
}
