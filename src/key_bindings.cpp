#include "key_bindings.h"

namespace D2RAccess::KeyBindings {
namespace {
using D2RL::Input::Key;
using D2RL::Input::Modifier;
using Play::Command;

constexpr Row Table[] = {
	{{"keyboard-attack", "Fight with the left skill (hold)", Key::A, Modifier::None}, Command::Attack, Where::Play, Menu::ClickLeft},
	// The game's own W swaps weapons, so a menu does not let it through either.
	{{"keyboard-cast", "Fight with the right skill (hold)", Key::W, Modifier::None}, Command::Cast, Where::Play, Menu::Nothing},
	{{"keyboard-target-next", "Next monster", Key::Tab, Modifier::None}, Command::TargetNext, Where::Play, Menu::ListNext},
	{{"keyboard-target-previous", "Previous monster", Key::Tab, Modifier::Shift}, Command::TargetPrevious, Where::Play, Menu::ListPrevious},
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
	{{"keyboard-use", "Act on the target, or use the nearest thing; in a menu, right click", Key::D, Modifier::None}, Command::Interact, Where::Play, Menu::ClickRight},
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
	{{"keyboard-left-skill", "Choose the skill of the left hand", Key::S, Modifier::Shift}, Command::LeftSkill, Where::Anywhere},
	{{"keyboard-settings", "Open or close the settings list", Key::S, Modifier::Control}, Command::Settings, Where::Anywhere},
	{{"keyboard-settings-change", "Open the group or change the setting (settings list open)", Key::Space, Modifier::None}, Command::SettingsChange, Where::SettingsList},
	{{"keyboard-settings-back", "Back to the groups (settings list open)", Key::Backspace, Modifier::None}, Command::SettingsBack, Where::SettingsList},
	{{"keyboard-settings-lower", "Lower the setting (settings list open)", Key::Space, Modifier::Shift}, Command::SettingsLower, Where::SettingsList},
	{{"keyboard-click-shift", "Shift+A: attack in place in play; left click with Shift (equip) in a menu", Key::A, Modifier::Shift}, Command::Attack, Where::PlayAsShift, Menu::ClickLeft},
	{{"keyboard-click-control", "Menu: left click with Ctrl (sell, move, drop)", Key::A, Modifier::Control}, Command::Attack, Where::PlayAsShift, Menu::ClickLeft},
	{{"keyboard-click-alt", "Menu: left click with Alt", Key::A, Modifier::Alt}, Command::Attack, Where::PlayAsShift, Menu::ClickLeft},
	{{"keyboard-right-click-shift", "Menu: right click with Shift", Key::D, Modifier::Shift}, Command::None, Where::Play, Menu::ClickRight},
	{{"keyboard-right-click-control", "Menu: right click with Ctrl", Key::D, Modifier::Control}, Command::None, Where::Play, Menu::ClickRight},
	{{"keyboard-right-click-alt", "Menu: right click with Alt", Key::D, Modifier::Alt}, Command::None, Where::Play, Menu::ClickRight},
	{{"keyboard-transmute", "Menu: transmute (Horadric Cube)", Key::T, Modifier::Alt}, Command::None, Where::Play, Menu::Transmute},
	{{"keyboard-sort", "Menu: sort the items", Key::S, Modifier::Alt}, Command::None, Where::Play, Menu::Sort},
	{{"keyboard-fill-belt", "Menu: fill the belt from the inventory", Key::F, Modifier::Alt}, Command::None, Where::Play, Menu::FillBelt},
	{{"keyboard-repair", "Menu: repair", Key::R, Modifier::Shift}, Command::None, Where::Play, Menu::Repair},
};

// The menu watches the page keys itself for Ctrl and Shift together, its jump of ten pages
// (menu_keys.cpp); a binding has one modifier, so the loader reports either half of it.
bool PageJump(Command command) {
	return command == Command::ReadFirst || command == Command::ReadLast || command == Command::CompareItem || command == Command::CompareEquipped;
}
}

std::span<const Row> Rows() { return Table; }

bool Types(Modifier modifier) { return modifier == Modifier::None || modifier == Modifier::Shift; }

Verdict Resolve(const Row& row, bool pressed, Modifier modifier, const Context& context) {
	const bool hold = Play::IsHold(row.command);
	// A release is always the game's too, and ends the hold wherever the player has got to since.
	if (!pressed) return {.command = row.command, .hold = hold ? HoldChange::End : HoldChange::None};
	if (context.cinematic) return {};
	if (row.where == Where::SettingsList && !context.settings) return {};
	// What types a letter is the text's. The settings list goes before a menu's box, which the
	// player opened it over, and after chat, which they opened over it.
	if (Types(modifier) && (context.typing || (context.menuBox && !context.settings))) return {};
	const bool inMenu = !context.playing && context.menu;
	if (inMenu && !context.settings && row.menu != Menu::None) {
		const bool list = row.menu == Menu::ListNext || row.menu == Menu::ListPrevious;
		if (hold && row.where == Where::Play) return {.kept = true, .command = row.command, .menu = row.menu, .hold = HoldChange::Track};
		if (!list || context.menuList) return {.kept = true, .menu = row.menu};
	}
	if (inMenu && context.controlShift && PageJump(row.command)) return {.kept = true};
	if (row.command == Command::None) return {};
	if (context.editing && (row.command == Command::Swap || row.command == Command::LeftSkill)) return {};
	const bool playOnly = row.where == Where::Play || row.where == Where::PlayAsShift;
	if (playOnly && (!context.playing || context.typing)) return {};
	if (row.where == Where::PlayAsShift && modifier != Modifier::Shift) return {};
	return {.kept = true, .command = row.command, .hold = hold ? HoldChange::Begin : HoldChange::None};
}
}
