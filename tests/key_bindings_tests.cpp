#include "key_bindings.h"
#include "service_keys.h"
#include "test_support.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::KeyBindings;
using D2RL::Input::Key;
using D2RL::Input::Modifier;
using Play::Command;

namespace {
const Row& Find(std::string_view id) {
	for (const Row& row : Rows()) if (id == row.key.id) return row;
	Check(false, std::string("a row is called ") + std::string(id));
	return Rows().front();
}
Verdict Press(const Row& row, const Context& context) { return Resolve(row, true, row.key.modifier, context); }
bool Games(const Verdict& verdict) { return !verdict.kept && verdict.command == Command::None && verdict.menu == Menu::None && verdict.hold == HoldChange::None; }

const Context InPlay{.playing = true};
const Context InMenu{.menu = true, .menuList = true};
const Context InSkillList{.menu = true, .menuList = true, .skillList = true};

// The keys, and what they do in play and in a menu, as they were when the table was made.
struct Today { const char* id; Key key; Modifier modifier; Command play; Menu menu; };
constexpr Today Layout[] = {
	{"skill-one", Key::Q, Modifier::None, Command::Skill1, Menu::None},
	{"skill-two", Key::E, Modifier::None, Command::Skill2, Menu::None},
	{"skill-three", Key::R, Modifier::None, Command::Skill3, Menu::None},
	{"skill-four", Key::A, Modifier::None, Command::Skill4, Menu::ClickLeft},
	{"skill-five", Key::D, Modifier::None, Command::Skill5, Menu::ClickRight},
	{"skill-six", Key::G, Modifier::None, Command::Skill6, Menu::None},
	{"skill-seven", Key::C, Modifier::None, Command::Skill7, Menu::None},
	{"skill-eight", Key::V, Modifier::None, Command::Skill8, Menu::None},
	{"skill-one-in-place", Key::Q, Modifier::Shift, Command::Skill1, Menu::None},
	{"skill-two-in-place", Key::E, Modifier::Shift, Command::Skill2, Menu::None},
	{"skill-three-in-place", Key::R, Modifier::Shift, Command::Skill3, Menu::Repair},
	{"skill-four-in-place", Key::A, Modifier::Shift, Command::Skill4, Menu::ClickLeft},
	{"skill-five-in-place", Key::D, Modifier::Shift, Command::Skill5, Menu::ClickRight},
	{"skill-six-in-place", Key::G, Modifier::Shift, Command::Skill6, Menu::None},
	{"skill-seven-in-place", Key::C, Modifier::Shift, Command::Skill7, Menu::None},
	{"skill-eight-in-place", Key::V, Modifier::Shift, Command::Skill8, Menu::None},
	{"steer-toward", Key::W, Modifier::None, Command::Toward, Menu::Nothing},
	{"steer-away", Key::S, Modifier::None, Command::Away, Menu::None},
	{"steer-toward-shift", Key::W, Modifier::Shift, Command::Toward, Menu::Nothing},
	{"steer-away-shift", Key::S, Modifier::Shift, Command::Away, Menu::None},
	{"keyboard-target-next", Key::Tab, Modifier::None, Command::TargetNext, Menu::ListNext},
	{"keyboard-target-previous", Key::Tab, Modifier::Shift, Command::TargetPrevious, Menu::ListPrevious},
	{"pack-next", Key::B, Modifier::None, Command::PackNext, Menu::None},
	{"pack-previous", Key::B, Modifier::Shift, Command::PackPrevious, Menu::None},
	{"pack-nearest", Key::B, Modifier::Control, Command::PackNearest, Menu::None},
	{"jump-unexplored-next", Key::H, Modifier::None, Command::UnexploredNext, Menu::None},
	{"jump-unexplored-previous", Key::H, Modifier::Shift, Command::UnexploredPrevious, Menu::None},
	{"jump-loot-next", Key::J, Modifier::None, Command::LootNext, Menu::Detail},
	{"jump-loot-previous", Key::J, Modifier::Shift, Command::LootPrevious, Menu::None},
	{"jump-object-next", Key::K, Modifier::None, Command::ObjectNext, Menu::None},
	{"jump-object-previous", Key::K, Modifier::Shift, Command::ObjectPrevious, Menu::None},
	{"jump-exit-next", Key::L, Modifier::None, Command::ExitNext, Menu::None},
	{"jump-exit-previous", Key::L, Modifier::Shift, Command::ExitPrevious, Menu::None},
	{"jump-player-next", Key::Semicolon, Modifier::None, Command::PlayerNext, Menu::None},
	{"jump-player-previous", Key::Semicolon, Modifier::Shift, Command::PlayerPrevious, Menu::None},
	{"jump-town-next", Key::Quote, Modifier::None, Command::TownNext, Menu::None},
	{"jump-town-previous", Key::Quote, Modifier::Shift, Command::TownPrevious, Menu::None},
	{"jump-enemy-nearest", Key::Tab, Modifier::Control, Command::EnemyNearest, Menu::PanelNext},
	{"jump-unexplored-nearest", Key::H, Modifier::Control, Command::UnexploredNearest, Menu::None},
	{"jump-loot-nearest", Key::J, Modifier::Control, Command::LootNearest, Menu::None},
	{"jump-object-nearest", Key::K, Modifier::Control, Command::ObjectNearest, Menu::None},
	{"jump-exit-nearest", Key::L, Modifier::Control, Command::ExitNearest, Menu::None},
	{"jump-player-nearest", Key::Semicolon, Modifier::Control, Command::PlayerNearest, Menu::None},
	{"jump-town-nearest", Key::Quote, Modifier::Control, Command::TownNearest, Menu::None},
	{"describe", Key::Comma, Modifier::None, Command::Describe, Menu::Detail},
	{"describe-shift", Key::Comma, Modifier::Shift, Command::Describe, Menu::Detail},
	{"act", Key::F, Modifier::None, Command::Act, Menu::None},
	{"act-in-place", Key::F, Modifier::Shift, Command::ActInPlace, Menu::None},
	{"keyboard-walk", Key::Home, Modifier::Shift, Command::WalkToTarget, Menu::None},
	{"keyboard-retreat", Key::R, Modifier::Control, Command::Retreat, Menu::RepairAll},
	{"keyboard-stop", Key::End, Modifier::None, Command::Stop, Menu::MenuNext},
	{"keyboard-room", Key::Y, Modifier::Control, Command::RoomLayout, Menu::None},
	{"keyboard-area-description", Key::Y, Modifier::Shift, Command::AreaDescription, Menu::None},
	{"keyboard-companions", Key::Z, Modifier::Shift, Command::Companions, Menu::None},
	{"keyboard-read-previous", Key::PageUp, Modifier::None, Command::ReadPrevious, Menu::TabPrevious},
	{"keyboard-read-next", Key::PageDown, Modifier::None, Command::ReadNext, Menu::TabNext},
	{"keyboard-read-first", Key::PageUp, Modifier::Control, Command::ReadFirst, Menu::None},
	{"keyboard-read-last", Key::PageDown, Modifier::Control, Command::ReadLast, Menu::None},
	{"keyboard-compare-item", Key::PageUp, Modifier::Shift, Command::CompareItem, Menu::None},
	{"keyboard-compare-equipped", Key::PageDown, Modifier::Shift, Command::CompareEquipped, Menu::None},
	{"keyboard-stash-page-previous", Key::PageUp, Modifier::Alt, Command::None, Menu::PagePrevious},
	{"keyboard-stash-page-next", Key::PageDown, Modifier::Alt, Command::None, Menu::PageNext},
	{"keyboard-repeat", Key::Home, Modifier::None, Command::Repeat, Menu::MenuPrevious},
	{"keyboard-swap", Key::Y, Modifier::None, Command::Swap, Menu::None},
	{"screen-quest-log", Key::Q, Modifier::Alt, Command::QuestLog, Menu::None},
	{"screen-character", Key::C, Modifier::Alt, Command::CharacterScreen, Menu::None},
	{"skill-list-right", Key::S, Modifier::Alt, Command::RightSkills, Menu::Sort},
	{"skill-list-left", Key::A, Modifier::Alt, Command::LeftSkills, Menu::ClickLeft},
	{"run-or-walk", Key::R, Modifier::Alt, Command::RunOrWalk, Menu::None},
	{"keyboard-settings", Key::S, Modifier::Control, Command::Settings, Menu::None},
	{"keyboard-settings-change", Key::Space, Modifier::None, Command::None, Menu::None},
	{"keyboard-settings-back", Key::Backspace, Modifier::None, Command::None, Menu::None},
	{"keyboard-settings-lower", Key::Space, Modifier::Shift, Command::None, Menu::None},
	{"keyboard-click-control", Key::A, Modifier::Control, Command::None, Menu::ClickLeft},
	{"keyboard-right-click-control", Key::D, Modifier::Control, Command::None, Menu::ClickRight},
	{"keyboard-right-click-alt", Key::D, Modifier::Alt, Command::None, Menu::ClickRight},
	{"keyboard-transmute", Key::T, Modifier::Alt, Command::None, Menu::Transmute},
	{"keyboard-fill-belt", Key::F, Modifier::Alt, Command::None, Menu::FillBelt},
	{"keyboard-usable-next", Key::U, Modifier::None, Command::None, Menu::Usable},
	{"keyboard-usable-previous", Key::U, Modifier::Shift, Command::None, Menu::Usable},
};

void NoTwoShareAKey() {
	std::vector<KeyDefault> all;
	for (const Row& row : Rows()) all.push_back(row.key);
	for (const KeyDefault* key : ServiceKeys::All) all.push_back(*key);
	std::map<std::pair<Key, Modifier>, std::string> keys;
	std::set<std::string> ids;
	for (const auto& key : all) {
		const auto [at, fresh] = keys.try_emplace({key.key, key.modifier}, key.id);
		Check(fresh, std::string(key.id) + " has a key of its own, not that of " + at->second);
		Check(ids.insert(key.id).second, std::string(key.id) + " is one action");
		// The loader takes a stable, lowercase ASCII id (the SDK's input.h).
		for (const char* letter = key.id; *letter; ++letter)
			Check((*letter >= 'a' && *letter <= 'z') || *letter == '-', std::string(key.id) + " is an id the loader takes");
		Check(key.label && *key.label, std::string(key.id) + " has a label");
	}
	Check(all.size() == 78 + 16, "every key registered today is in the tables");
}

// A key registered with a literal of its own would escape the test above.
void NoKeyIsRegisteredElsewhere(const std::filesystem::path& source) {
	size_t files = 0;
	for (const auto& entry : std::filesystem::directory_iterator(source)) {
		const auto name = entry.path().filename().string();
		if (!entry.is_regular_file() || name == "key_default.h" || name == "input_actions.cpp") continue;
		std::ifstream in(entry.path(), std::ios::binary);
		const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
		++files;
		Check(text.find("defaultPrimary") == std::string::npos && text.find("ActionRegistrationSize") == std::string::npos,
			name + " takes its keys from service_keys.h or key_bindings.h");
	}
	Check(files > 100, "the sources were searched");
}

void TodaysKeysResolveAsTheyDid() {
	Check(std::size(Layout) == Rows().size(), "every row is in today's layout");
	for (const Today& today : Layout) {
		const Row& row = Find(today.id);
		const std::string id = today.id;
		Check(row.key.key == today.key && row.key.modifier == today.modifier, id + " is on its key");
		const Verdict play = Press(row, InPlay);
		Check(play.command == today.play && play.menu == Menu::None && play.kept == (today.play != Command::None), id + " in play");
		Check(play.hold == (Play::IsHold(today.play) ? HoldChange::Begin : Play::IsOnce(today.play) ? HoldChange::Once : HoldChange::None),
			id + " is held only to fight or walk, and an act is done once a press");
		const Verdict menu = Press(row, InMenu);
		Check(menu.menu == today.menu, id + " in a menu");
		if (today.menu != Menu::None) Check(menu.kept, id + " is the menu's");
		else if (row.where == Where::Anywhere || row.where == Where::Screens) Check(menu.kept && menu.command == today.play, id + " works in a menu as in play");
		else Check(Games(menu), id + " is the game's in a menu");
		Check(menu.hold != HoldChange::Begin, id + " begins no hold in a menu");
		Check(Games(Press(row, {.cinematic = true, .playing = true})), id + " is the game's in a cinematic");
	}
	for (const char* id : {"keyboard-target-next", "keyboard-target-previous"})
		Check(Games(Press(Find(id), {.menu = true})), "Tab is the game's in a menu with the list setting off");
	for (const char* id : {"skill-four", "skill-five", "skill-four-in-place", "skill-three-in-place", "steer-toward"})
		Check(Press(Find(id), InMenu).hold == HoldChange::Track, "a held key of play acts once in a menu");
	for (const char* id : {"keyboard-read-first", "keyboard-read-last", "keyboard-compare-item", "keyboard-compare-equipped"}) {
		const Verdict jump = Press(Find(id), {.menu = true, .controlShift = true});
		Check(jump.kept && jump.command == Command::None, "Ctrl+Shift with a page key is the menu's own jump");
		Check(Press(Find(id), {.playing = true, .controlShift = true}).command != Command::None, "and only in a menu");
	}
	// Ctrl+Tab is the nearest monster in play and the next panel in a menu, never both.
	const Row& nearest = Find("jump-enemy-nearest");
	Check(Press(nearest, InPlay).command == Command::EnemyNearest && Press(nearest, InPlay).menu == Menu::None, "Ctrl+Tab in play takes a monster");
	Check(Press(nearest, InMenu).command == Command::None && Press(nearest, InMenu).menu == Menu::PanelNext, "and in a menu changes panel only");
	for (const char* id : {"jump-enemy-nearest", "keyboard-target-previous"}) {
		const Verdict back = Press(Find(id), {.menu = true, .menuList = true, .controlShift = true});
		Check(back.kept && back.menu == Menu::None && back.command == Command::None, "Ctrl+Shift+Tab is the menu's to watch for");
	}
	for (const char* id : {"keyboard-repeat", "keyboard-stop"}) {
		const Verdict ends = Press(Find(id), {.menu = true, .settings = true});
		Check(ends.kept && ends.command == Command::None && ends.menu != Menu::None, "Home and End over a menu are the settings list's");
	}
	Check(Press(Find("keyboard-swap"), {}).command == Command::Swap, "the keys that work anywhere do with no menu up");
	Check(Games(Press(Find("jump-unexplored-next"), {})), "and the ones of play do not");
	Check(Games(Press(Find("keyboard-swap"), {.editing = true})), "a text the game edits out of play takes the letters that work anywhere");
}

void TheMenusWatchOnTheDeathScreen() {
	Check(!MenuKeyWorksDead('U', false, false, false) && !MenuKeyWorksDead('U', true, false, false), "U and Shift+U are the living's");
	Check(MenuKeyWorksDead('A', false, false, false), "A presses the death screen's button");
	Check(!MenuKeyWorksDead('A', true, false, false) && !MenuKeyWorksDead('A', false, true, false), "Shift+A and Ctrl+A do not");
	Check(!MenuKeyWorksDead('D', false, false, false), "D is the living's");
	Check(MenuKeyWorksDead(static_cast<uint32_t>(Key::Backslash), false, false, false), "backslash says again");
	Check(MenuKeyWorksDead(static_cast<uint32_t>(Key::Home), false, false, false), "so does Home");
	Check(!MenuKeyWorksDead(static_cast<uint32_t>(Key::Tab), false, true, false), "Ctrl+Tab changes no panel");
}

void TheSettingsList() {
	const std::pair<const char*, Command> keys[] = {{"keyboard-settings-change", Command::SettingsChange},
		{"keyboard-settings-back", Command::SettingsBack}, {"keyboard-settings-lower", Command::SettingsLower}};
	for (const auto& [id, command] : keys)
		for (const Context& context : {Context{.playing = true, .settings = true}, Context{.menu = true, .settings = true},
			Context{.menu = true, .menuBox = true, .settings = true}, Context{.settings = true}})
			Check(Press(Find(id), context).command == command, "the open list has its keys, over a menu's box of text too");
	const Context over{.menu = true, .menuList = true, .settings = true};
	Check(Press(Find("keyboard-read-next"), over).command == Command::ReadNext, "the page keys step through the list over a menu");
	Check(Games(Press(Find("keyboard-transmute"), over)) && Games(Press(Find("skill-five"), over)), "the menu's other keys rest meanwhile");
	for (const char* id : {"skill-list-right", "skill-list-left"})
		for (const bool list : {false, true}) {
			const Verdict rests = Press(Find(id), {.menu = true, .skillList = list, .settings = true});
			Check(rests.kept && rests.command == Command::None && rests.menu == Menu::None, std::string(id) + " opens nothing over a menu under the settings list");
		}
}

void ATextGetsItsKeys() {
	for (const Row& row : Rows()) {
		const std::string id = row.key.id;
		const bool types = Types(row.key.modifier);
		const Verdict chat = Press(row, {.playing = true, .typing = true});
		if (types || row.where != Where::Anywhere) Check(Games(chat), id + " does nothing while a line of chat is typed");
		else Check(chat.command == row.command, id + " types nothing and works anywhere");
		if (types) {
			Check(Games(Press(row, {.playing = true, .typing = true, .settings = true})), id + " is chat's over the settings list too");
			Check(Games(Press(row, {.menu = true, .menuBox = true, .menuList = true})), id + " is the menu box's");
		} else Check(Press(row, {.menu = true, .menuBox = true, .menuList = true}).menu == Press(row, InMenu).menu, id + " types nothing in a menu's box");
		Check(Press(row, {.typing = true, .menu = true, .menuList = true}).menu == Menu::None, id + " is no key of the menu under a line of chat");
		if (row.where != Where::Screens) continue;
		// Outside a menu's own keys, no screen opens over a text half typed.
		if (row.menu == Menu::None) Check(Games(Press(row, {.menu = true, .menuBox = true})), id + " opens nothing over a box of text");
		Check(Press(row, {.playing = true, .editing = true}).command == Command::None, id + " opens nothing while the game edits a text");
	}
}

// The act key and the Alt row, wherever they are pressed.
void ActsAndScreens() {
	for (const auto& [id, command] : {std::pair{"act", Command::Act}, std::pair{"act-in-place", Command::ActInPlace}}) {
		const Verdict play = Press(Find(id), InPlay);
		Check(play.kept && play.command == command && play.hold == HoldChange::Once, std::string(id) + " acts once a press in play");
		for (const Context& context : {InMenu, InSkillList, Context{}, Context{.playing = true, .typing = true}})
			Check(Games(Press(Find(id), context)), std::string(id) + " is the game's anywhere else");
	}
	const std::pair<const char*, Command> screens[] = {{"screen-quest-log", Command::QuestLog}, {"screen-character", Command::CharacterScreen},
		{"skill-list-right", Command::RightSkills}, {"skill-list-left", Command::LeftSkills}, {"run-or-walk", Command::RunOrWalk}};
	for (const auto& [id, command] : screens) {
		const Row& row = Find(id);
		for (const Context& context : {InPlay, InSkillList}) {
			const Verdict pressed = Press(row, context);
			Check(pressed.kept && pressed.command == command && pressed.menu == Menu::None && pressed.hold == HoldChange::Once,
				std::string(id) + " does the same in play and in the list of skills, once a press");
		}
		Check(Games(Press(row, {.playing = true, .typing = true})) && Games(Press(row, {})), std::string(id) + " leaves a line of chat, and what is no game, alone");
	}
	// Held down they would stop and then let go of the target, or swap back and forth.
	for (const auto& [id, command] : {std::pair{"keyboard-stop", Command::Stop}, std::pair{"keyboard-retreat", Command::Retreat},
		std::pair{"keyboard-swap", Command::Swap}, std::pair{"keyboard-walk", Command::WalkToTarget}}) {
		const Verdict pressed = Press(Find(id), InPlay);
		Check(pressed.command == command && pressed.hold == HoldChange::Once, std::string(id) + " acts once a press");
	}
	for (const auto& [id, menu] : {std::pair{"skill-list-right", Menu::Sort}, std::pair{"skill-list-left", Menu::ClickLeft}}) {
		const Verdict pressed = Press(Find(id), InMenu);
		Check(pressed.kept && pressed.menu == menu && pressed.command == Command::None && pressed.hold == HoldChange::None,
			std::string(id) + " keeps its work in every other menu");
	}
}

// Ctrl with a jump key: the nearest of its kind, in play alone. In a menu Ctrl+Tab is the next panel and no jump.
void TheNearestOfAKind() {
	const std::pair<const char*, const char*> pairs[] = {{"jump-enemy-nearest", "keyboard-target-next"}, {"jump-unexplored-nearest", "jump-unexplored-next"},
		{"jump-loot-nearest", "jump-loot-next"}, {"jump-object-nearest", "jump-object-next"}, {"jump-exit-nearest", "jump-exit-next"},
		{"jump-player-nearest", "jump-player-next"}, {"jump-town-nearest", "jump-town-next"}};
	for (const auto& [id, step] : pairs) {
		const Verdict pressed = Press(Find(id), InPlay);
		Check(Find(id).key.key == Find(step).key.key && Find(id).key.modifier == Modifier::Control, std::string(id) + " is Ctrl with the kind's own key");
		Check(pressed.kept && pressed.hold == HoldChange::Once && pressed.command != Press(Find(step), InPlay).command,
			std::string(id) + " is kept from the game, is no step, and is said once a press");
		const Row& row = Find(id);
		for (const Context& context : {InMenu, InSkillList, Context{.menu = true}, Context{}, Context{.playing = true, .typing = true}})
			Check(Press(row, context).command == Command::None && (Games(Press(row, context)) || (context.menu && row.menu == Menu::PanelNext)),
				std::string(id) + " does nothing in a menu or a text");
	}
}

// The eight skill keys: plain and with Shift in play, and Shift assigns in the list of skills.
void SkillKeys() {
	constexpr const char* names[] = {"one", "two", "three", "four", "five", "six", "seven", "eight"};
	for (int slot = 0; slot < Play::SkillSlots; ++slot) {
		const std::string plain = std::string("skill-") + names[slot], still = plain + "-in-place";
		Check(Find(plain).key.key == Find(still).key.key && !Find(plain).inPlace && Find(still).inPlace, plain + " and Shift with it are one key");
		for (const auto& id : {plain, still}) {
			const Verdict play = Press(Find(id), InPlay);
			Check(play.command == Play::SkillOf(slot) && play.hold == HoldChange::Begin, id + " casts its slot");
			Check(Games(Press(Find(id), {.playing = true, .typing = true})), id + " is a letter while the player types");
		}
		const Verdict assign = Press(Find(still), InSkillList);
		Check(assign.kept && assign.command == Play::AssignOf(slot) && assign.menu == Menu::None && assign.hold == HoldChange::Once, still + " assigns once a press in the list of skills");
		const Verdict pointed = Press(Find(plain), InSkillList);
		Check(pointed.menu == Find(plain).menu && Play::AssignSlot(pointed.command) < 0, plain + " clicks there or is the game's, as in any menu");
		Check(Play::AssignSlot(Press(Find(still), InMenu).command) < 0, still + " assigns in no other menu");
		Context settings = InSkillList;
		settings.settings = true;
		Check(Games(Press(Find(still), settings)), still + " assigns nothing under the settings list");
	}
}

// Where a press is one of play. Any other spends its key.
void WhereTheKeysPlay() {
	Check(Plays(InPlay) && Plays({.playing = true, .settings = true}), "in play, the settings list open or not");
	for (const Context& context : {Context{}, InMenu, InSkillList, Context{.menu = true, .menuBox = true}, Context{.playing = true, .typing = true},
		Context{.cinematic = true, .playing = true}})
		Check(!Plays(context), "not in a menu, a dialogue, the list of skills, a chat or a cinematic");
}

// H 100 ms before the new area was there had no word at all.
void WhileAnAreaLoads() {
	const Context loading{.playing = true, .loading = true};
	Check(!Plays(loading), "the loading screen is no play");
	for (const Row& row : Rows()) {
		const std::string id = row.key.id;
		if (row.where == Where::Screens) {
			const Verdict pressed = Press(row, loading);
			Check(pressed.kept && pressed.command == Command::None && pressed.menu == Menu::None, id + " opens no screen under the loading screen");
			Check(OutOfPlay(row, loading) == Unplayed::Loading && OutOfPlay(row, {.loading = true, .menu = true}) == Unplayed::Loading,
				id + " is said to be unavailable, on the screen that opens a game too");
			Check(OutOfPlay(row, InMenu) == Unplayed::Nothing, id + " is at home in a menu");
			continue;
		}
		if (row.where != Where::Play || row.command == Command::None) {
			Check(OutOfPlay(row, loading) == Unplayed::Nothing, id + " has its meaning there too, or none in play");
			continue;
		}
		const Verdict pressed = Press(row, loading);
		Check(pressed.kept && pressed.command == Command::None && pressed.hold == HoldChange::None, id + " does nothing, and opens nothing of the game's");
		Check((OutOfPlay(row, loading) == Unplayed::Loading) == (row.command != Command::Stop), id + " is said to be unavailable; only the stop key has nothing to say");
		Check(OutOfPlay(row, {.playing = true, .loading = true, .typing = true}) == Unplayed::Nothing, id + " may be a letter");
		Check(OutOfPlay(row, InMenu) != Unplayed::Loading, id + " in a menu is no key pressed too early");
	}
	Check(OutOfPlay(Find("act"), InMenu) == Unplayed::InMenu && OutOfPlay(Find("jump-unexplored-next"), InMenu) == Unplayed::Nothing, "one that acts leaves a line in a menu");
}

// 2026-12-30: Q, F, W and I were silent on the death screen.
void OnTheDeathScreen() {
	const Context dead{.menu = true, .dead = true};
	for (const char* id : {"skill-one", "skill-three-in-place", "act", "steer-toward", "steer-away", "jump-unexplored-next", "keyboard-swap", "keyboard-retreat",
		"screen-character", "skill-list-right", "keyboard-companions", "run-or-walk"}) {
		const Verdict pressed = Press(Find(id), dead);
		Check(OutOfPlay(Find(id), dead) == Unplayed::Dead && pressed.kept && pressed.command == Command::None && pressed.menu == Menu::None,
			std::string(id) + " is told that the player is dead, and does nothing");
		Check(OutOfPlay(Find(id), {.typing = true, .dead = true}) != Unplayed::Dead, std::string(id) + " is the text's while one is typed");
	}
	for (const char* id : {"skill-four", "jump-loot-next", "describe", "describe-shift", "keyboard-target-next", "keyboard-stop", "keyboard-repeat", "keyboard-read-next", "keyboard-settings"})
		Check(OutOfPlay(Find(id), dead) != Unplayed::Dead, std::string(id) + " works there as in any menu");
	Check(Press(Find("skill-four"), dead).menu == Menu::ClickLeft, "A clicks the button that goes on");
	// One rule for every key there is and will be: it works the screen, or it is for the living.
	size_t working = 0;
	for (const Row& row : Rows()) {
		const bool works = WorksDead(row.key.id);
		working += works;
		for (const Context& context : {dead, Context{.menu = true, .settings = true, .dead = true}, Context{.menu = true, .skillList = true, .dead = true}}) {
			const Verdict pressed = Press(row, context);
			Check((OutOfPlay(row, context) == Unplayed::Dead) == !works, std::string(row.key.id) + " is told, or works");
			if (!works) Check(pressed.kept && pressed.command == Command::None && pressed.menu == Menu::None && pressed.hold == HoldChange::None, std::string(row.key.id) + " does nothing");
		}
	}
	for (const auto* key : ServiceKeys::All) working += WorksDead(key->id);
	Check(WorksDead("survey-repeat") && !WorksDead("vitals-life") && !WorksDead("npc-toggle") && !WorksDead("a-key-of-next-year"), "a service's key too, and one nobody has thought of yet");
	Check(working == 17, "every id that works is a key's");
	for (const Command command : {Command::Act, Command::RunOrWalk, Command::QuestLog, Command::Skill1, Command::Swap}) Check(NeedsLife(command), "a command of the living");
	for (const Command command : {Command::None, Command::Stop, Command::Repeat, Command::Settings, Command::TestHalt}) Check(!NeedsLife(command), "not of the living alone");
}

// With the keyboard's menus switched off by a check of the start, the menu keys are answered all the same.
void WithTheMenusOff() {
	const Context menu{};
	Check(MenuKeyUnanswered(Find("skill-four"), menu, true) && MenuKeyUnanswered(Find("jump-loot-next"), menu, true), "a click and a description have nobody else");
	Check(!MenuKeyUnanswered(Find("keyboard-read-next"), menu, true) && MenuKeyUnanswered(Find("keyboard-read-next"), menu, false),
		"a key that stands for the right stick still reads, unless no menu can be read");
	Check(!MenuKeyUnanswered(Find("act"), menu, false), "a key with nothing to do in a menu is not one of its keys");
	Check(!MenuKeyUnanswered(Find("screen-character"), menu, false) && !MenuKeyUnanswered(Find("keyboard-settings"), menu, false), "the screens and the settings answer themselves");
	for (const auto& context : {Context{.playing = true}, Context{.cinematic = true}, Context{.loading = true}, Context{.typing = true}, Context{.settings = true}})
		Check(!MenuKeyUnanswered(Find("skill-four"), context, false), "in play, in a cinematic, while loading, typing or in the settings list it has its meaning there");
}

// Comma is J in a menu, and over a menu with the settings list open it still has an answer.
void TheDescribeKey() {
	for (const char* id : {"describe", "describe-shift"}) {
		const Row& row = Find(id);
		for (const Context& context : {InMenu, InSkillList, Context{.menu = true, .dead = true}}) {
			const Verdict pressed = Press(row, context);
			Check(pressed.kept && pressed.menu == Press(Find("jump-loot-next"), context).menu && pressed.command == Command::None, std::string(id) + " is J in a menu");
		}
		for (const Context& context : {Context{.menu = true, .settings = true}, Context{.settings = true}}) {
			const Verdict pressed = Press(row, context);
			Check(pressed.kept && pressed.command == Command::Describe && pressed.menu == Menu::None && pressed.hold == HoldChange::Once,
				std::string(id) + " answers over the settings list out of play");
		}
	}
	Check(MenuKeyWorksDead(static_cast<uint32_t>(Key::Comma), false, false, false) && MenuKeyWorksDead(static_cast<uint32_t>(Key::Comma), true, false, false),
		"comma reads on the death screen");
}

void ReleasesEndHolds() {
	for (int bits = 0; bits < 1 << 11; ++bits) {
		const auto on = [bits](int bit) { return (bits >> bit & 1) != 0; };
		const Context context{on(0), on(1), on(2), on(3), on(4), on(5), on(6), on(7), on(8), on(9), on(10)};
		for (const Row& row : Rows()) {
			const Verdict up = Resolve(row, false, row.key.modifier, context);
			Check(!up.kept && up.menu == Menu::None, "a release is never kept from the game");
			Check((up.hold == HoldChange::End) == (Play::IsHold(row.command) || Play::IsOnce(row.command)) && (up.hold == HoldChange::None || up.command == row.command),
				"a release ends its hold wherever the player is");
		}
	}
}
}

int main(int count, char** arguments) {
	NoTwoShareAKey();
	Check(count > 1, "the source folder is given");
	NoKeyIsRegisteredElsewhere(arguments[1]);
	TodaysKeysResolveAsTheyDid();
	TheMenusWatchOnTheDeathScreen();
	TheSettingsList();
	ATextGetsItsKeys();
	ActsAndScreens();
	TheNearestOfAKind();
	SkillKeys();
	WhereTheKeysPlay();
	WhileAnAreaLoads();
	OnTheDeathScreen();
	WithTheMenusOff();
	TheDescribeKey();
	ReleasesEndHolds();
	Passed();
}
