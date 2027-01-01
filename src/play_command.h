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
	// The next pack of enemies, the one before, and the nearest by its nearest member (pack_service.h).
	PackNext, PackPrevious, PackNearest,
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
	Toward, Away, // walk to the target; back away from the enemies
	Skill1, Skill2, Skill3, Skill4, Skill5, Skill6, Skill7, Skill8, // the skills of the game's slots F1 to F8
	// In the list of skills: the skill under the cursor goes to that slot.
	Assign1, Assign2, Assign3, Assign4, Assign5, Assign6, Assign7, Assign8,
	// Says what the current target is, without where it is (describe_service.h).
	Describe,
	// A skill key pressed while the describe key is down: what the skill of that slot is. It casts nothing.
	DescribeSkill1, DescribeSkill2, DescribeSkill3, DescribeSkill4, DescribeSkill5, DescribeSkill6, DescribeSkill7, DescribeSkill8,
	// Console only, for the first live tests.
	TestRun, TestPlain, TestHalt, TestStatus, LogOn, LogOff,
	Explore, // chooses the unexplored ground to go to first, and walks there
};

inline constexpr Command SkillHolds[] = {Command::Skill1, Command::Skill2, Command::Skill3, Command::Skill4,
	Command::Skill5, Command::Skill6, Command::Skill7, Command::Skill8};
inline constexpr Command Holds[] = {Command::Toward, Command::Away, Command::Skill1, Command::Skill2, Command::Skill3, Command::Skill4,
	Command::Skill5, Command::Skill6, Command::Skill7, Command::Skill8};

// Done once however long the key is down: a repeat would shut the screen it opened, act twice, or say
// the same thing over and over. A held jump key would survey the level and cut its own answer off at each repeat;
// a held stop key would stop, then let go of the target.
inline constexpr Command Onces[] = {Command::Act, Command::ActInPlace, Command::WalkToTarget, Command::Retreat, Command::Stop, Command::Swap, Command::QuestLog, Command::CharacterScreen,
	Command::RightSkills, Command::LeftSkills, Command::RunOrWalk, Command::Describe,
	Command::TargetNext, Command::TargetPrevious, Command::UnexploredNext, Command::UnexploredPrevious, Command::LootNext, Command::LootPrevious,
	Command::ObjectNext, Command::ObjectPrevious, Command::ExitNext, Command::ExitPrevious, Command::PlayerNext, Command::PlayerPrevious,
	Command::TownNext, Command::TownPrevious,
	Command::EnemyNearest, Command::UnexploredNearest, Command::LootNearest, Command::ObjectNearest, Command::ExitNearest,
	Command::PlayerNearest, Command::TownNearest, Command::PackNext, Command::PackPrevious, Command::PackNearest,
	Command::Assign1, Command::Assign2, Command::Assign3, Command::Assign4, Command::Assign5, Command::Assign6, Command::Assign7, Command::Assign8};

constexpr bool IsHold(Command command) {
	for (const Command hold : Holds) if (hold == command) return true;
	return false;
}
constexpr bool IsOnce(Command command) {
	for (const Command once : Onces) if (once == command) return true;
	return false;
}

// The orders that take the character, or stop it.
constexpr bool IsOrder(Command command) {
	return command == Command::Act || command == Command::ActInPlace || command == Command::WalkToTarget || command == Command::Explore
		|| command == Command::Retreat || command == Command::Stop;
}
// For the log.
constexpr const char* OrderName(Command command) {
	switch (command) {
	case Command::Act:          return "act";
	case Command::ActInPlace:   return "act in place";
	case Command::WalkToTarget: return "walk to the target";
	case Command::Explore:      return "explore";
	case Command::Retreat:      return "retreat";
	case Command::Stop:         return "stop";
	default:                    return "no order";
	}
}

// The slot of a skill key or of an assignment, 0 to 7, and back; -1 and None for anything else.
inline constexpr int SkillSlots = 8;
constexpr int SkillSlot(Command command) {
	return command >= Command::Skill1 && command <= Command::Skill8 ? static_cast<int>(command) - static_cast<int>(Command::Skill1) : -1;
}
constexpr int AssignSlot(Command command) {
	return command >= Command::Assign1 && command <= Command::Assign8 ? static_cast<int>(command) - static_cast<int>(Command::Assign1) : -1;
}
constexpr int DescribeSlot(Command command) {
	return command >= Command::DescribeSkill1 && command <= Command::DescribeSkill8 ? static_cast<int>(command) - static_cast<int>(Command::DescribeSkill1) : -1;
}
constexpr Command DescribeOf(int slot) {
	return slot >= 0 && slot < SkillSlots ? static_cast<Command>(static_cast<int>(Command::DescribeSkill1) + slot) : Command::None;
}
constexpr Command SkillOf(int slot) {
	return slot >= 0 && slot < SkillSlots ? static_cast<Command>(static_cast<int>(Command::Skill1) + slot) : Command::None;
}
constexpr Command AssignOf(int slot) {
	return slot >= 0 && slot < SkillSlots ? static_cast<Command>(static_cast<int>(Command::Assign1) + slot) : Command::None;
}
}
