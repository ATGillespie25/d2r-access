#pragma once

#include <cstdint>

namespace D2RAccess::Play {
enum class Command : uint32_t {
	None, Interact, TargetNext, TargetPrevious, ItemNext, ItemPrevious, NpcNext, NpcPrevious, ObjectNext, ObjectPrevious, WalkToTarget, Explore,
	Retreat, Stop, RoomLayout,
	// The pad's BACK + right stick up and BACK + RT: the area's description, the next companion.
	AreaDescription, Companions,
	ReadPrevious, ReadNext, ReadFirst, ReadLast, CompareItem, CompareEquipped, Repeat,
	// Alt+PageUp/PageDown: the shared stash's page before and after.
	StashPagePrevious, StashPageNext,
	// In a menu: the description of what the cursor is on, the pad's right stick up.
	ReadDetail,
	// Space and the right stick right on the settings list: open a group, or change
	// what the list stands on; Backspace and the stick left: back to the groups.
	Settings, SettingsChange, SettingsBack,
	// LB and RB (Shift+Space) on the settings list: a setting one value down or up.
	SettingsLower, SettingsRaise,
	// LB alone in play, with the list shut: the audible loot filter on or off (a tester, 2026-10-14).
	LootFilter,
	// In play and in a menu: the game's own key for it is W, the right hand's.
	Swap,
	// In play and in a menu: the list of skills for the left hand. The game's
	// own key, S, opens the right hand's and it has none for the left.
	LeftSkill,
	// The fighting keys are holds; their presses arrive through g_pressed.
	Attack, Cast,
	// In a menu only: a click with Shift, Ctrl or Alt held, and a press of a button of the menu.
	ClickLeft, ClickRight, Transmute, Sort, FillBelt, Repair,
	// Console only, for the first live tests.
	TestRun, TestPlain, TestHalt, TestStatus, LogOn, LogOff,
};
}
