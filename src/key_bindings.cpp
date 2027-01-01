#include "key_bindings.h"
#include "service_keys.h"

#include <algorithm>
#include <iterator>

namespace D2RAccess::KeyBindings {
namespace {
using D2RL::Input::Key;
using D2RL::Input::Modifier;
using Play::Command;

constexpr Row Table[] = {
	// The game's slots F1 to F8, in the order the left hand has them.
	{{"skill-one", "Skill 1: cast at the target, hold to go on", Key::Q, Modifier::None}, Command::Skill1},
	{{"skill-two", "Skill 2: cast at the target, hold to go on", Key::E, Modifier::None}, Command::Skill2},
	{{"skill-three", "Skill 3: cast at the target, hold to go on", Key::R, Modifier::None}, Command::Skill3},
	{{"skill-four", "Skill 4: cast at the target, hold to go on; in a menu, left click", Key::A, Modifier::None}, Command::Skill4, Where::Play, Menu::ClickLeft},
	{{"skill-five", "Skill 5: cast at the target, hold to go on; in a menu, right click", Key::D, Modifier::None}, Command::Skill5, Where::Play, Menu::ClickRight},
	{{"skill-six", "Skill 6: cast at the target, hold to go on", Key::G, Modifier::None}, Command::Skill6},
	{{"skill-seven", "Skill 7: cast at the target, hold to go on", Key::C, Modifier::None}, Command::Skill7},
	{{"skill-eight", "Skill 8: cast at the target, hold to go on", Key::V, Modifier::None}, Command::Skill8},
	{{"skill-one-in-place", "Skill 1 from where you stand; in the list of skills, assign", Key::Q, Modifier::Shift}, Command::Skill1, Where::Play, Menu::None, true},
	{{"skill-two-in-place", "Skill 2 from where you stand; in the list of skills, assign", Key::E, Modifier::Shift}, Command::Skill2, Where::Play, Menu::None, true},
	{{"skill-three-in-place", "Skill 3 from where you stand; in the list of skills, assign; in a menu, repair", Key::R, Modifier::Shift}, Command::Skill3, Where::Play, Menu::Repair, true},
	{{"skill-four-in-place", "Skill 4 from where you stand; in the list of skills, assign; in a menu, left click with Shift (equip)", Key::A, Modifier::Shift}, Command::Skill4, Where::Play, Menu::ClickLeft, true},
	{{"skill-five-in-place", "Skill 5 from where you stand; in the list of skills, assign; in a menu, right click with Shift", Key::D, Modifier::Shift}, Command::Skill5, Where::Play, Menu::ClickRight, true},
	{{"skill-six-in-place", "Skill 6 from where you stand; in the list of skills, assign", Key::G, Modifier::Shift}, Command::Skill6, Where::Play, Menu::None, true},
	{{"skill-seven-in-place", "Skill 7 from where you stand; in the list of skills, assign", Key::C, Modifier::Shift}, Command::Skill7, Where::Play, Menu::None, true},
	{{"skill-eight-in-place", "Skill 8 from where you stand; in the list of skills, assign", Key::V, Modifier::Shift}, Command::Skill8, Where::Play, Menu::None, true},
	// The game's own W swaps weapons, so a menu does not let it through either.
	{{"steer-toward", "Walk toward the target (hold)", Key::W, Modifier::None}, Command::Toward, Where::Play, Menu::Nothing},
	{{"steer-away", "Back away from the enemies (hold)", Key::S, Modifier::None}, Command::Away},
	// Shift is down whenever a skill is cast in place: the held key goes on, and the game gets no W or S of it.
	{{"steer-toward-shift", "Walk toward the target, with Shift down (hold)", Key::W, Modifier::Shift}, Command::Toward, Where::Play, Menu::Nothing},
	{{"steer-away-shift", "Back away from the enemies, with Shift down (hold)", Key::S, Modifier::Shift}, Command::Away},
	{{"keyboard-target-next", "Next monster", Key::Tab, Modifier::None}, Command::TargetNext, Where::Play, Menu::ListNext},
	{{"keyboard-target-previous", "Previous monster", Key::Tab, Modifier::Shift}, Command::TargetPrevious, Where::Play, Menu::ListPrevious},
	// In a menu B is the game's, and shuts the bag.
	{{"pack-next", "Target: next pack of monsters", Key::B, Modifier::None}, Command::PackNext},
	{{"pack-previous", "Target: previous pack of monsters", Key::B, Modifier::Shift}, Command::PackPrevious},
	{{"pack-nearest", "Target: the nearest pack, by its nearest monster", Key::B, Modifier::Control}, Command::PackNearest},
	{{"jump-unexplored-next", "Target: next unexplored ground", Key::H, Modifier::None}, Command::UnexploredNext},
	{{"jump-unexplored-previous", "Target: previous unexplored ground", Key::H, Modifier::Shift}, Command::UnexploredPrevious},
	{{"jump-loot-next", "Target: next item on the ground; in a menu, read the description", Key::J, Modifier::None}, Command::LootNext, Where::Play, Menu::Detail},
	{{"jump-loot-previous", "Target: previous item on the ground", Key::J, Modifier::Shift}, Command::LootPrevious},
	{{"jump-object-next", "Target: next object", Key::K, Modifier::None}, Command::ObjectNext},
	{{"jump-object-previous", "Target: previous object", Key::K, Modifier::Shift}, Command::ObjectPrevious},
	{{"jump-exit-next", "Target: next way out", Key::L, Modifier::None}, Command::ExitNext},
	{{"jump-exit-previous", "Target: previous way out", Key::L, Modifier::Shift}, Command::ExitPrevious},
	{{"jump-player-next", "Target: next player", Key::Semicolon, Modifier::None}, Command::PlayerNext},
	{{"jump-player-previous", "Target: previous player", Key::Semicolon, Modifier::Shift}, Command::PlayerPrevious},
	{{"jump-town-next", "Target: next townsperson", Key::Quote, Modifier::None}, Command::TownNext},
	{{"jump-town-previous", "Target: previous townsperson", Key::Quote, Modifier::Shift}, Command::TownPrevious},
	{{"jump-enemy-nearest", "Target: the nearest monster", Key::Tab, Modifier::Control}, Command::EnemyNearest, Where::Play, Menu::PanelNext},
	{{"jump-unexplored-nearest", "Target: the nearest unexplored ground", Key::H, Modifier::Control}, Command::UnexploredNearest},
	{{"jump-loot-nearest", "Target: the nearest item on the ground", Key::J, Modifier::Control}, Command::LootNearest},
	{{"jump-object-nearest", "Target: the nearest object", Key::K, Modifier::Control}, Command::ObjectNearest},
	{{"jump-exit-nearest", "Target: the nearest way out", Key::L, Modifier::Control}, Command::ExitNearest},
	{{"jump-player-nearest", "Target: the nearest player", Key::Semicolon, Modifier::Control}, Command::PlayerNearest},
	{{"jump-town-nearest", "Target: the nearest townsperson", Key::Quote, Modifier::Control}, Command::TownNearest},
	{{"describe", "Describe the target; with a skill key, the skill; in a menu, read the description", Key::Comma, Modifier::None}, Command::Describe, Where::Play, Menu::Detail},
	// For Shift held first.
	{{"describe-shift", "Describe, with Shift down", Key::Comma, Modifier::Shift}, Command::Describe, Where::Play, Menu::Detail},
	{{"act", "Act on the target, however far; with none, the nearest enemy, loot or chest", Key::F, Modifier::None}, Command::Act},
	{{"act-in-place", "Act on the target; strike an enemy from where you stand", Key::F, Modifier::Shift}, Command::ActInPlace},
	{{"keyboard-walk", "Walk to the target", Key::Home, Modifier::Shift}, Command::WalkToTarget},
	{{"keyboard-retreat", "Retreat to the way you came in; in a menu, repair all", Key::R, Modifier::Control}, Command::Retreat, Where::Play, Menu::RepairAll},
	{{"keyboard-stop", "Stop walking or fighting; else let go of the target", Key::End, Modifier::None}, Command::Stop, Where::Play, Menu::MenuNext},
	{{"keyboard-room", "Say the ways out of this room", Key::Y, Modifier::Control}, Command::RoomLayout},
	{{"keyboard-area-description", "Describe the area you are in", Key::Y, Modifier::Shift}, Command::AreaDescription},
	{{"keyboard-companions", "The next companion: summons, mercenary, party", Key::Z, Modifier::Shift}, Command::Companions},
	{{"keyboard-read-previous", "Read: previous", Key::PageUp, Modifier::None}, Command::ReadPrevious, Where::Anywhere, Menu::TabPrevious},
	{{"keyboard-read-next", "Read: next", Key::PageDown, Modifier::None}, Command::ReadNext, Where::Anywhere, Menu::TabNext},
	{{"keyboard-read-first", "Read: previous category, or first", Key::PageUp, Modifier::Control}, Command::ReadFirst, Where::Anywhere},
	{{"keyboard-read-last", "Read: next category, or last", Key::PageDown, Modifier::Control}, Command::ReadLast, Where::Anywhere},
	{{"keyboard-compare-item", "Compare: the item in full", Key::PageUp, Modifier::Shift}, Command::CompareItem, Where::Anywhere},
	{{"keyboard-compare-equipped", "Compare: the item equipped", Key::PageDown, Modifier::Shift}, Command::CompareEquipped, Where::Anywhere},
	{{"keyboard-stash-page-previous", "Menu: shared stash, previous page", Key::PageUp, Modifier::Alt}, Command::None, Where::Play, Menu::PagePrevious},
	{{"keyboard-stash-page-next", "Menu: shared stash, next page", Key::PageDown, Modifier::Alt}, Command::None, Where::Play, Menu::PageNext},
	{{"keyboard-repeat", "Say it again", Key::Home, Modifier::None}, Command::Repeat, Where::Anywhere, Menu::MenuPrevious},
	{{"keyboard-swap", "Swap weapons", Key::Y, Modifier::None}, Command::Swap, Where::Anywhere},
	{{"screen-quest-log", "Quest log", Key::Q, Modifier::Alt}, Command::QuestLog, Where::Screens},
	{{"screen-character", "Character screen", Key::C, Modifier::Alt}, Command::CharacterScreen, Where::Screens},
	{{"skill-list-right", "Choose the skill of the right hand; in a menu, sort the items", Key::S, Modifier::Alt}, Command::RightSkills, Where::Screens, Menu::Sort},
	{{"skill-list-left", "Choose the skill of the left hand; in a menu, left click with Alt", Key::A, Modifier::Alt}, Command::LeftSkills, Where::Screens, Menu::ClickLeft},
	{{"run-or-walk", "Run or walk", Key::R, Modifier::Alt}, Command::RunOrWalk, Where::Screens},
	{{"keyboard-settings", "Open or close the settings list", Key::S, Modifier::Control}, Command::Settings, Where::Anywhere},
	{{"keyboard-settings-change", "Open the group or change the setting (settings list open)", Key::Space, Modifier::None}, Command::SettingsChange, Where::SettingsList},
	{{"keyboard-settings-back", "Back to the groups (settings list open)", Key::Backspace, Modifier::None}, Command::SettingsBack, Where::SettingsList},
	{{"keyboard-settings-lower", "Lower the setting (settings list open)", Key::Space, Modifier::Shift}, Command::SettingsLower, Where::SettingsList},
	{{"keyboard-click-control", "Menu: left click with Ctrl (sell, move, drop)", Key::A, Modifier::Control}, Command::None, Where::Play, Menu::ClickLeft},
	{{"keyboard-right-click-control", "Menu: right click with Ctrl", Key::D, Modifier::Control}, Command::None, Where::Play, Menu::ClickRight},
	{{"keyboard-right-click-alt", "Menu: right click with Alt", Key::D, Modifier::Alt}, Command::None, Where::Play, Menu::ClickRight},
	{{"keyboard-transmute", "Menu: transmute (Horadric Cube)", Key::T, Modifier::Alt}, Command::None, Where::Play, Menu::Transmute},
	{{"keyboard-fill-belt", "Menu: fill the belt from the inventory", Key::F, Modifier::Alt}, Command::None, Where::Play, Menu::FillBelt},
	{{"keyboard-usable-next", "Menu: next usable place; with an empty hand, the room left", Key::U, Modifier::None}, Command::None, Where::Play, Menu::Usable},
	{{"keyboard-usable-previous", "Menu: previous usable place", Key::U, Modifier::Shift}, Command::None, Where::Play, Menu::Usable},
};

// The menu watches the page keys itself for Ctrl and Shift together, its jump of ten pages
// (menu_keys.cpp); a binding has one modifier, so the loader reports either half of it.
bool PageJump(Command command) {
	return command == Command::ReadFirst || command == Command::ReadLast || command == Command::CompareItem || command == Command::CompareEquipped;
}
}

std::span<const Row> Rows() { return Table; }

bool WorksDead(std::string_view id) {
	constexpr std::string_view Working[] = {
		"skill-four", "keyboard-target-next", "keyboard-target-previous", "jump-loot-next", "describe", "describe-shift", // the button, the list, the description
		"keyboard-stop", "keyboard-read-previous", "keyboard-read-next", "keyboard-read-first", "keyboard-read-last",
		"keyboard-repeat", "survey-repeat",
		"keyboard-settings", "keyboard-settings-change", "keyboard-settings-back", "keyboard-settings-lower",
	};
	return std::ranges::find(Working, id) != std::end(Working);
}

bool MenuKeyWorksDead(uint32_t key, bool shift, bool control, bool alt) {
	if (shift + control + alt > 1) return false;
	const auto modifier = shift ? Modifier::Shift : control ? Modifier::Control : alt ? Modifier::Alt : Modifier::None;
	const auto is = [&](const KeyDefault& each) { return static_cast<uint32_t>(each.key) == key && each.modifier == modifier; };
	// Say again, on backslash, is a service's key and no row here.
	if (is(ServiceKeys::SurveyRepeat)) return true;
	return std::ranges::any_of(Table, [&](const Row& row) { return is(row.key) && WorksDead(row.key.id); });
}

bool NeedsLife(Command command) {
	bool needs = false;
	for (const Row& row : Table) {
		if (command == Command::None || row.command != command) continue;
		if (WorksDead(row.key.id)) return false;
		needs = true;
	}
	return needs;
}

bool Types(Modifier modifier) { return modifier == Modifier::None || modifier == Modifier::Shift; }

bool Plays(const Context& context) { return context.playing && !context.loading && !context.typing && !context.cinematic; }

// The stop key has nothing to stop there.
Unplayed OutOfPlay(const Row& row, const Context& context) {
	const bool play = row.where == Where::Play;
	if (context.dead && !context.cinematic && !context.typing && !context.editing && !context.menuBox && !context.loading && !WorksDead(row.key.id)) return Unplayed::Dead;
	if ((!play && row.where != Where::Screens) || row.command == Command::None || row.command == Command::Stop) return Unplayed::Nothing;
	if (context.cinematic || context.typing || context.editing || context.menuBox) return Unplayed::Nothing;
	if (context.loading) return Unplayed::Loading;
	if (!play || row.menu != Menu::None || context.settings || context.skillList) return Unplayed::Nothing;
	return Play::IsOrder(row.command) || Play::SkillSlot(row.command) >= 0 ? Unplayed::InMenu : Unplayed::Nothing;
}

bool MenuKeyUnanswered(const Row& row, const Context& context, bool reading) {
	if (context.playing || context.cinematic || context.loading || context.typing || context.settings || row.menu == Menu::None) return false;
	return row.where == Where::Play || (row.where == Where::Anywhere && !reading);
}

Verdict Resolve(const Row& row, bool pressed, Modifier modifier, const Context& context) {
	const bool hold = Play::IsHold(row.command), once = Play::IsOnce(row.command);
	// A release is always the game's too, and ends the hold wherever the player has got to since.
	if (!pressed) return {.command = row.command, .hold = hold || once ? HoldChange::End : HoldChange::None};
	if (context.cinematic) return {};
	if (row.where == Where::SettingsList && !context.settings) return {};
	// What types a letter is the text's. The settings list goes before a menu's box, which the
	// player opened it over, and after chat, which they opened over it.
	if (Types(modifier) && (context.typing || (context.menuBox && !context.settings))) return {};
	const bool inMenu = !context.playing && context.menu;
	// The menu under a line of chat hears nothing of it: Ctrl+A there marks the text, and would drop an item.
	if (inMenu && context.typing && !context.settings && row.menu != Menu::None) return {};
	// OutOfPlay has it said.
	if (inMenu && context.dead && !WorksDead(row.key.id)) return {.kept = true};
	// Over a menu the settings list has nothing further to read, and the key says so.
	if (row.command == Command::Describe && context.settings && !context.playing) return {.kept = true, .command = row.command, .hold = HoldChange::Once};
	const bool screen = row.where == Where::Screens;
	// A screen's key opens nothing under the loading screen: kept, and OutOfPlay has it said.
	if (screen && context.loading && !context.typing && !context.menuBox && !context.editing) return {.kept = true};
	// Ctrl+Shift+Tab, the menu before (menu_keys.cpp): the loader reports it as one of the Tab rows.
	if (inMenu && context.controlShift && row.key.key == D2RL::Input::Key::Tab) return {.kept = true};
	// Over a menu Home and End are the settings list's ends, and do nothing else.
	if (inMenu && context.settings && (row.menu == Menu::MenuPrevious || row.menu == Menu::MenuNext)) return {.kept = true, .menu = row.menu};
	// In the list of skills Shift with a slot's key puts the skill under the cursor there.
	if (inMenu && context.skillList && !context.settings && row.inPlace && Play::SkillSlot(row.command) >= 0)
		return {.kept = true, .command = Play::AssignOf(Play::SkillSlot(row.command)), .hold = HoldChange::Once};
	// The list of skills is shut, or given to the other hand, by the keys that open it.
	if (inMenu && !context.settings && !(screen && context.skillList) && row.menu != Menu::None) {
		const bool list = row.menu == Menu::ListNext || row.menu == Menu::ListPrevious;
		if (hold && row.where == Where::Play) return {.kept = true, .command = row.command, .menu = row.menu, .hold = HoldChange::Track};
		if (!list || context.menuList) return {.kept = true, .menu = row.menu};
	}
	if (inMenu && context.controlShift && PageJump(row.command)) return {.kept = true};
	if (row.command == Command::None) return {};
	if (context.editing && row.command == Command::Swap) return {};
	if (screen) {
		if (context.typing || context.menuBox || context.editing || (!context.playing && !context.menu)) return {};
		// With the settings list over a menu the key's work there rests; it opens nothing instead.
		if (inMenu && row.menu != Menu::None && (context.settings || !context.skillList)) return {.kept = true};
	}
	if (row.where == Where::Play && (!context.playing || context.typing)) return {};
	// Kept, or the game's own H would open its help over the new area; the player is told that it can't be done now.
	if (row.where == Where::Play && context.loading) return {.kept = true};
	return {.kept = true, .command = row.command, .hold = hold ? HoldChange::Begin : once ? HoldChange::Once : HoldChange::None};
}
}
