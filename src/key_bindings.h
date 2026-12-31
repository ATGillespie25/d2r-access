#pragma once

#include "key_default.h"
#include "play_command.h"

#include <cstdint>
#include <span>
#include <string_view>

// The keys of keyboard play and what each means where it is pressed. Pure: keyboard_service
// gathers the Context, asks Resolve, and carries the answer out.
namespace D2RAccess::KeyBindings {
// What a key does to an open menu (keyboard_menu.h).
enum class Menu : uint8_t {
	None, ClickLeft, ClickRight, TabPrevious, TabNext, MenuPrevious, MenuNext, Detail, PagePrevious, PageNext,
	ListPrevious, ListNext, // only while Tab steps through the menu as a list
	RepairAll, Repair, Transmute, Sort, FillBelt,
	Usable,                 // with Shift, the previous one
	PanelPrevious, PanelNext,
	Nothing,                // kept from the game, and that is all
};

// Where the command of a row works.
enum class Where : uint8_t {
	Play,         // in play only
	Anywhere,     // in play, in menus and out of a game
	Screens,      // in play and in menus, but never while a text is typed: opens a screen of the game
	SettingsList, // while the settings list is open
};

struct Row {
	KeyDefault key;
	Play::Command command = Play::Command::None;
	Where where = Where::Play;
	Menu menu = Menu::None;
	bool inPlace = false; // a skill key's cast that does not walk
};

std::span<const Row> Rows();

// Whether a key pressed with this modifier types a letter, or edits a text.
bool Types(D2RL::Input::Modifier modifier);

struct Context {
	bool cinematic = false;    // one is playing: every key is the game's
	bool playing = false;      // in play, as of the last update
	bool loading = false;      // the loading screen is up, which is over the world and no menu
	bool typing = false;       // the player types a line of chat, in play or over a menu (typing_guard.h)
	bool menu = false;         // a menu is up
	bool menuBox = false;      // the menu's cursor is on a box of text
	bool menuList = false;     // Tab steps through the menu as a list
	bool skillList = false;    // the game's list of skills is open, for either hand
	bool settings = false;     // the settings list is open
	bool editing = false;      // the game says it is editing a text
	bool dead = false;         // the character is dead, and the death screen up or coming up
	bool controlShift = false; // Ctrl and Shift are both down, which no binding can say
};

// Whether a key of the mod, by its id, works on the death screen: those that work the screen itself, say again and open the
// settings list. Every other one, a service's or one yet to come too, is "You are dead" there and does nothing.
bool WorksDead(std::string_view id);
// The same of a key the menus watch themselves (menu_keys.cpp), by its virtual key and what is held with it.
bool MenuKeyWorksDead(uint32_t key, bool shift, bool control, bool alt);
// Whether the command asks for a living player: a key has it, and none that works on the death screen.
bool NeedsLife(Play::Command command);

// Whether the keys play: no menu, no loading screen, no text being typed, no cinematic. A key pressed while they do not is no press
// of play when they do again (Play::Requests::Takes).
bool Plays(const Context& context);

// What becomes of a key that went down while the keys did not play.
enum class Unplayed : uint8_t {
	Nothing, // it has a meaning there, or is typed
	Loading, // it is for play, and the area is still loading: said
	Dead,    // it is for the living: said
	InMenu,  // it would act on the world, and means nothing in the menu that is up: only logged
};
Unplayed OutOfPlay(const Row& row, const Context& context);
// Whether a key of the menus that went down there has nobody to answer it while those keys are switched off.
// `reading`: menus can still be read, so the keys that stand for the pad's right stick have an answer.
bool MenuKeyUnanswered(const Row& row, const Context& context, bool reading);

enum class HoldChange : uint8_t { None, Track, Begin, Once, End };

struct Verdict {
	bool kept = false; // the mod's: the game does not get the key
	Play::Command command = Play::Command::None;
	Menu menu = Menu::None;
	// Track: the hold is down and does nothing by itself. Begin: down, and its command begins.
	// Once: no hold, but its command is done once a press.
	// After any of these, only the first press of the key counts: a held key repeats its press.
	HoldChange hold = HoldChange::None;
};

// `modifier` is the one the key was pressed with, which the player may have changed in Options.
Verdict Resolve(const Row& row, bool pressed, D2RL::Input::Modifier modifier, const Context& context);
}
